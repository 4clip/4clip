import { create } from 'zustand';
import * as Device from 'expo-device';
import { AiroClient, type CallResult, type AiroClientOptions, type AiroSocket } from '../api/AiroClient';
import { emptyAiroState } from '../api/reducer';
import { type ConnectionStatus, type HymnSearchResult, type Permission, type AiroState, type AiroTarget } from '../api/protocol';
import { createDiscovery, type DiscoveredAiro, type Discovery } from '../discovery/Discovery';
import { parseAiroPairLink } from '../pairing/parseAiroLink';
import {
  clearToken,
  getKnownAiros,
  getToken,
  forgetAiro,
  rememberAiro,
  renameAiro,
  saveToken,
  type KnownAiro,
} from '../storage/airoStorage';
import { t } from '../i18n';

type Toast = { id: number; message: string } | null;

interface AiroStore {
  status: ConnectionStatus;
  state: AiroState;
  permissions: Permission[];
  latencyMs: number | null;
  target: AiroTarget | null;
  knownAiros: KnownAiro[];
  discoveredAiros: DiscoveredAiro[];
  errorCode: string | null;
  errorMessage: string | null;
  toast: Toast;
  clientName: string;
  initialize: () => Promise<void>;
  connect: (target: AiroTarget) => Promise<void>;
  connectByLink: (url: string) => Promise<boolean>;
  reconnectKnown: (airo: KnownAiro) => Promise<void>;
  forgetKnownAiro: (airo: KnownAiro) => Promise<void>;
  renameKnownAiro: (airo: KnownAiro, name: string) => Promise<void>;
  disconnect: () => void;
  pauseForBackground: () => void;
  resumeFromBackground: () => Promise<void>;
  startDiscovery: () => void;
  stopDiscovery: () => void;
  clearError: () => void;
  dismissToast: () => void;
  call: (name: string, params?: Record<string, string | number | boolean>) => Promise<CallResult>;
  searchHymns: (query: string, options?: { hymnal?: string; limit?: number }) => Promise<HymnSearchResult[]>;
  hasPermission: (permission: Permission) => boolean;
}

export class AiroSearchError extends Error {
  constructor(readonly code: string | undefined, message: string) {
    super(message);
    this.name = 'AiroSearchError';
  }
}

let client: AiroClient | null = null;
let discovery: Discovery | null = null;
let toastTimer: ReturnType<typeof setTimeout> | null = null;
let toastSequence = 0;
let initialized = false;

export interface AiroStoreStorage {
  getToken: typeof getToken;
  saveToken: typeof saveToken;
  clearToken: typeof clearToken;
  getKnownAiros: typeof getKnownAiros;
  rememberAiro: typeof rememberAiro;
  forgetAiro: typeof forgetAiro;
  renameAiro: typeof renameAiro;
}

export interface AiroStoreDependencies {
  createClient: (options: AiroClientOptions) => AiroClient;
  storage: AiroStoreStorage;
  createDiscovery: () => Discovery;
}

const defaultDependencies: AiroStoreDependencies = {
  createClient: (options) => new AiroClient(options),
  storage: { getToken, saveToken, clearToken, getKnownAiros, rememberAiro, forgetAiro, renameAiro },
  createDiscovery,
};
let dependencies = defaultDependencies;

function setToast(message: string): void {
  toastSequence += 1;
  useAiroStore.setState({ toast: { id: toastSequence, message } });
  if (toastTimer) clearTimeout(toastTimer);
  toastTimer = setTimeout(() => useAiroStore.setState({ toast: null }), 3200);
}

function socketFactory(url: string): AiroSocket {
  return new WebSocket(url) as unknown as AiroSocket;
}

/**
 * Ao abrir o app, volta sozinho ao último Airo usado (se ainda há token para ele): o app pode ser
 * fechado pelo sistema no meio do evento, e o operador não deve ter que reconectar na mão.
 * Não age se o usuário já começou outra conexão (por exemplo, abrindo um link de pareamento).
 */
async function reconnectLastAiro(knownAiros: KnownAiro[]): Promise<void> {
  const last = knownAiros.reduce<KnownAiro | null>((latest, airo) => !latest || airo.lastUsed > latest.lastUsed ? airo : latest, null);
  if (!last) return;
  const token = await dependencies.storage.getToken(last.host, last.port).catch(() => null);
  if (!token || useAiroStore.getState().target) return;
  await useAiroStore.getState().reconnectKnown(last);
}

export const useAiroStore = create<AiroStore>((set, get) => ({
  status: 'disconnected',
  state: emptyAiroState,
  permissions: [],
  latencyMs: null,
  target: null,
  knownAiros: [],
  discoveredAiros: [],
  errorCode: null,
  errorMessage: null,
  toast: null,
  clientName: Device.deviceName || Device.modelName || 'Airo Remoto',

  initialize: async () => {
    if (initialized) return;
    initialized = true;
    const knownAiros = await dependencies.storage.getKnownAiros();
    set({ knownAiros });
    get().startDiscovery();
    await reconnectLastAiro(knownAiros);
  },

  connect: async (target) => {
    client?.disconnect();
    set({
      status: target.pairingCode && !target.token ? 'pairing' : 'connecting',
      target,
      state: emptyAiroState,
      permissions: [],
      latencyMs: null,
      errorCode: null,
      errorMessage: null,
    });
    const currentClient = dependencies.createClient({
      createSocket: socketFactory,
      storage: dependencies.storage,
      clientName: get().clientName,
    });
    client = currentClient;
    currentClient.on('status', (status) => { if (client === currentClient) set({ status }) });
    currentClient.on('permissions', (permissions) => { if (client === currentClient) set({ permissions }) });
    currentClient.on('state', (state) => { if (client === currentClient) set({ state }) });
    currentClient.on('serverInfo', (details) => {
      if (client !== currentClient) return;
      const current = get().target;
      if (!current) return;
      set({ target: {
        ...current,
        ...(details.host ? { name: details.host } : {}),
        ...('httpPort' in details ? { httpPort: details.httpPort ?? null } : {}),
        ...(typeof details.wsPort === 'number' ? { port: details.wsPort } : {}),
      } });
    });
    currentClient.on('latency', (latencyMs) => { if (client === currentClient) set({ latencyMs }) });
    currentClient.on('error', ({ code, message }) => { if (client === currentClient) set({ errorCode: code, errorMessage: message }) });
    currentClient.on('log', (message) => { if (client === currentClient) console.warn(message) });
    currentClient.on('status', (status) => {
      if (status !== 'connected' || client !== currentClient) return;
      const current = get().target;
      if (!current) return;
      void dependencies.storage.rememberAiro({
        host: current.host,
        port: current.port,
        httpPort: current.httpPort,
        name: current.name || current.host,
        lastUsed: Date.now(),
      }).then((known) => { if (client === currentClient) set({ knownAiros: known }) });
    });
    await currentClient.connect(target);
  },

  connectByLink: async (url) => {
    const parsed = parseAiroPairLink(url);
    if (!parsed.ok) {
      set({ errorCode: parsed.code, errorMessage: null });
      return false;
    }
    await get().connect({ ...parsed.target, pairingCode: parsed.target.code });
    return true;
  },

  reconnectKnown: async (airo) => {
    await get().connect({ host: airo.host, port: airo.port, httpPort: airo.httpPort, name: airo.name });
  },

  forgetKnownAiro: async (airo) => {
    try {
      const knownAiros = await dependencies.storage.forgetAiro(airo.host, airo.port);
      set({ knownAiros });
    } catch {
      set({ errorCode: 'storage_failed', errorMessage: null });
    }
  },

  renameKnownAiro: async (airo, name) => {
    try {
      const knownAiros = await dependencies.storage.renameAiro(airo.host, airo.port, name);
      set({ knownAiros });
    } catch {
      set({ errorCode: 'storage_failed', errorMessage: null });
    }
  },

  disconnect: () => {
    client?.disconnect();
    client = null;
    set({ status: 'disconnected', permissions: [], latencyMs: null });
  },

  pauseForBackground: () => client?.pauseForBackground(),

  resumeFromBackground: async () => client?.resumeFromBackground(),

  startDiscovery: () => {
    if (!discovery) discovery = dependencies.createDiscovery();
    discovery.start((discoveredAiros) => set({ discoveredAiros }), () => set({ errorCode: 'mdns_unavailable', errorMessage: null }));
  },

  stopDiscovery: () => discovery?.stop(),

  clearError: () => set({ errorCode: null, errorMessage: null }),

  dismissToast: () => {
    if (toastTimer) clearTimeout(toastTimer);
    toastTimer = null;
    set({ toast: null });
  },

  call: async (name, params) => {
    if (!client) throw new Error('O Airo está desconectado.');
    const result = await client.call(name, params);
    if (!result.ok) {
      const message = result.code === 'not_available' ? t.errors.not_available
        : result.error || (result.code === 'forbidden' ? t.common.forbidden : t.common.actionFailed);
      setToast(message);
    }
    return result;
  },

  searchHymns: async (query, options = {}) => {
    const result = await get().call('HymnSearch', {
      query,
      limit: options.limit ?? 20,
      ...(options.hymnal ? { hymnal: options.hymnal } : {}),
    });
    if (!result.ok) throw new AiroSearchError(result.code, result.error ?? result.code ?? t.common.actionFailed);
    return Array.isArray(result.results) ? result.results.filter(isHymnSearchResult) : [];
  },

  hasPermission: (permission) => get().permissions.includes(permission),
}));

function isHymnSearchResult(value: unknown): value is HymnSearchResult {
  if (!value || typeof value !== 'object') return false;
  const result = value as Partial<HymnSearchResult>;
  return typeof result.hymnal === 'string'
    && Number.isInteger(result.number)
    && typeof result.title === 'string';
}

export function showAiroToast(message: string): void {
  setToast(message);
}

export function clearAiroClientForTests(): void {
  client?.disconnect();
  client = null;
  discovery?.stop();
  discovery = null;
  initialized = false;
  if (toastTimer) clearTimeout(toastTimer);
  toastTimer = null;
}

export function configureAiroStoreDependencies(overrides: Partial<AiroStoreDependencies>): void {
  dependencies = { ...dependencies, ...overrides };
}

export function resetAiroStoreDependencies(): void {
  dependencies = defaultDependencies;
}
