import { create } from 'zustand';
import * as Device from 'expo-device';
import { FourclipClient, type CallResult, type FourclipClientOptions, type FourclipSocket } from '../api/FourclipClient';
import { emptyFourclipState } from '../api/reducer';
import { type ConnectionStatus, type HymnSearchResult, type Permission, type FourclipState, type FourclipTarget } from '../api/protocol';
import { createDiscovery, type DiscoveredFourclip, type Discovery } from '../discovery/Discovery';
import { parseFourclipPairLink } from '../pairing/parseFourclipLink';
import {
  clearToken,
  getKnownFourclips,
  getToken,
  forgetFourclip,
  rememberFourclip,
  renameFourclip,
  saveToken,
  type KnownFourclip,
} from '../storage/fourclipStorage';
import { t } from '../i18n';

type Toast = { id: number; message: string } | null;

interface FourclipStore {
  status: ConnectionStatus;
  state: FourclipState;
  permissions: Permission[];
  latencyMs: number | null;
  target: FourclipTarget | null;
  knownFourclips: KnownFourclip[];
  discoveredFourclips: DiscoveredFourclip[];
  errorCode: string | null;
  errorMessage: string | null;
  toast: Toast;
  clientName: string;
  initialize: () => Promise<void>;
  connect: (target: FourclipTarget) => Promise<void>;
  connectByLink: (url: string) => Promise<boolean>;
  reconnectKnown: (fourclip: KnownFourclip) => Promise<void>;
  forgetKnownFourclip: (fourclip: KnownFourclip) => Promise<void>;
  renameKnownFourclip: (fourclip: KnownFourclip, name: string) => Promise<void>;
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

export class FourclipSearchError extends Error {
  constructor(readonly code: string | undefined, message: string) {
    super(message);
    this.name = 'FourclipSearchError';
  }
}

let client: FourclipClient | null = null;
let discovery: Discovery | null = null;
let toastTimer: ReturnType<typeof setTimeout> | null = null;
let toastSequence = 0;
let initialized = false;

export interface FourclipStoreStorage {
  getToken: typeof getToken;
  saveToken: typeof saveToken;
  clearToken: typeof clearToken;
  getKnownFourclips: typeof getKnownFourclips;
  rememberFourclip: typeof rememberFourclip;
  forgetFourclip: typeof forgetFourclip;
  renameFourclip: typeof renameFourclip;
}

export interface FourclipStoreDependencies {
  createClient: (options: FourclipClientOptions) => FourclipClient;
  storage: FourclipStoreStorage;
  createDiscovery: () => Discovery;
}

const defaultDependencies: FourclipStoreDependencies = {
  createClient: (options) => new FourclipClient(options),
  storage: { getToken, saveToken, clearToken, getKnownFourclips, rememberFourclip, forgetFourclip, renameFourclip },
  createDiscovery,
};
let dependencies = defaultDependencies;

function setToast(message: string): void {
  toastSequence += 1;
  useFourclipStore.setState({ toast: { id: toastSequence, message } });
  if (toastTimer) clearTimeout(toastTimer);
  toastTimer = setTimeout(() => useFourclipStore.setState({ toast: null }), 3200);
}

function socketFactory(url: string): FourclipSocket {
  return new WebSocket(url) as unknown as FourclipSocket;
}

/**
 * Ao abrir o app, volta sozinho ao último 4clip usado (se ainda há token para ele): o app pode ser
 * fechado pelo sistema no meio do evento, e o operador não deve ter que reconectar na mão.
 * Não age se o usuário já começou outra conexão (por exemplo, abrindo um link de pareamento).
 */
async function reconnectLastFourclip(knownFourclips: KnownFourclip[]): Promise<void> {
  const last = knownFourclips.reduce<KnownFourclip | null>((latest, fourclip) => !latest || fourclip.lastUsed > latest.lastUsed ? fourclip : latest, null);
  if (!last) return;
  const token = await dependencies.storage.getToken(last.host, last.port).catch(() => null);
  if (!token || useFourclipStore.getState().target) return;
  await useFourclipStore.getState().reconnectKnown(last);
}

export const useFourclipStore = create<FourclipStore>((set, get) => ({
  status: 'disconnected',
  state: emptyFourclipState,
  permissions: [],
  latencyMs: null,
  target: null,
  knownFourclips: [],
  discoveredFourclips: [],
  errorCode: null,
  errorMessage: null,
  toast: null,
  clientName: Device.deviceName || Device.modelName || '4clip Remoto',

  initialize: async () => {
    if (initialized) return;
    initialized = true;
    const knownFourclips = await dependencies.storage.getKnownFourclips();
    set({ knownFourclips });
    get().startDiscovery();
    await reconnectLastFourclip(knownFourclips);
  },

  connect: async (target) => {
    client?.disconnect();
    set({
      status: target.pairingCode && !target.token ? 'pairing' : 'connecting',
      target,
      state: emptyFourclipState,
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
      void dependencies.storage.rememberFourclip({
        host: current.host,
        port: current.port,
        httpPort: current.httpPort,
        name: current.name || current.host,
        lastUsed: Date.now(),
      }).then((known) => { if (client === currentClient) set({ knownFourclips: known }) });
    });
    await currentClient.connect(target);
  },

  connectByLink: async (url) => {
    const parsed = parseFourclipPairLink(url);
    if (!parsed.ok) {
      set({ errorCode: parsed.code, errorMessage: null });
      return false;
    }
    await get().connect({ ...parsed.target, pairingCode: parsed.target.code });
    return true;
  },

  reconnectKnown: async (fourclip) => {
    await get().connect({ host: fourclip.host, port: fourclip.port, httpPort: fourclip.httpPort, name: fourclip.name });
  },

  forgetKnownFourclip: async (fourclip) => {
    try {
      const knownFourclips = await dependencies.storage.forgetFourclip(fourclip.host, fourclip.port);
      set({ knownFourclips });
    } catch {
      set({ errorCode: 'storage_failed', errorMessage: null });
    }
  },

  renameKnownFourclip: async (fourclip, name) => {
    try {
      const knownFourclips = await dependencies.storage.renameFourclip(fourclip.host, fourclip.port, name);
      set({ knownFourclips });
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
    discovery.start((discoveredFourclips) => set({ discoveredFourclips }), () => set({ errorCode: 'mdns_unavailable', errorMessage: null }));
  },

  stopDiscovery: () => discovery?.stop(),

  clearError: () => set({ errorCode: null, errorMessage: null }),

  dismissToast: () => {
    if (toastTimer) clearTimeout(toastTimer);
    toastTimer = null;
    set({ toast: null });
  },

  call: async (name, params) => {
    if (!client) throw new Error('O 4clip está desconectado.');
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
    if (!result.ok) throw new FourclipSearchError(result.code, result.error ?? result.code ?? t.common.actionFailed);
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

export function showFourclipToast(message: string): void {
  setToast(message);
}

export function clearFourclipClientForTests(): void {
  client?.disconnect();
  client = null;
  discovery?.stop();
  discovery = null;
  initialized = false;
  if (toastTimer) clearTimeout(toastTimer);
  toastTimer = null;
}

export function configureFourclipStoreDependencies(overrides: Partial<FourclipStoreDependencies>): void {
  dependencies = { ...dependencies, ...overrides };
}

export function resetFourclipStoreDependencies(): void {
  dependencies = defaultDependencies;
}
