import { create } from 'zustand';
import * as Device from 'expo-device';
import { TakeClient, type CallResult, type TakeClientOptions, type TakeSocket } from '../api/TakeClient';
import { emptyTakeState } from '../api/reducer';
import { type ConnectionStatus, type HymnSearchResult, type Permission, type TakeState, type TakeTarget } from '../api/protocol';
import { createDiscovery, type DiscoveredTake, type Discovery } from '../discovery/Discovery';
import { parseTakePairLink } from '../pairing/parseTakeLink';
import {
  clearToken,
  getKnownTakes,
  getToken,
  forgetTake,
  rememberTake,
  renameTake,
  saveToken,
  type KnownTake,
} from '../storage/takeStorage';
import { t } from '../i18n';

type Toast = { id: number; message: string } | null;

interface TakeStore {
  status: ConnectionStatus;
  state: TakeState;
  permissions: Permission[];
  latencyMs: number | null;
  target: TakeTarget | null;
  knownTakes: KnownTake[];
  discoveredTakes: DiscoveredTake[];
  errorCode: string | null;
  errorMessage: string | null;
  toast: Toast;
  clientName: string;
  initialize: () => Promise<void>;
  connect: (target: TakeTarget) => Promise<void>;
  connectByLink: (url: string) => Promise<boolean>;
  reconnectKnown: (take: KnownTake) => Promise<void>;
  forgetKnownTake: (take: KnownTake) => Promise<void>;
  renameKnownTake: (take: KnownTake, name: string) => Promise<void>;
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

export class TakeSearchError extends Error {
  constructor(readonly code: string | undefined, message: string) {
    super(message);
    this.name = 'TakeSearchError';
  }
}

let client: TakeClient | null = null;
let discovery: Discovery | null = null;
let toastTimer: ReturnType<typeof setTimeout> | null = null;
let toastSequence = 0;
let initialized = false;

export interface TakeStoreStorage {
  getToken: typeof getToken;
  saveToken: typeof saveToken;
  clearToken: typeof clearToken;
  getKnownTakes: typeof getKnownTakes;
  rememberTake: typeof rememberTake;
  forgetTake: typeof forgetTake;
  renameTake: typeof renameTake;
}

export interface TakeStoreDependencies {
  createClient: (options: TakeClientOptions) => TakeClient;
  storage: TakeStoreStorage;
  createDiscovery: () => Discovery;
}

const defaultDependencies: TakeStoreDependencies = {
  createClient: (options) => new TakeClient(options),
  storage: { getToken, saveToken, clearToken, getKnownTakes, rememberTake, forgetTake, renameTake },
  createDiscovery,
};
let dependencies = defaultDependencies;

function setToast(message: string): void {
  toastSequence += 1;
  useTakeStore.setState({ toast: { id: toastSequence, message } });
  if (toastTimer) clearTimeout(toastTimer);
  toastTimer = setTimeout(() => useTakeStore.setState({ toast: null }), 3200);
}

function socketFactory(url: string): TakeSocket {
  return new WebSocket(url) as unknown as TakeSocket;
}

/**
 * Ao abrir o app, volta sozinho ao último Take usado (se ainda há token para ele): o app pode ser
 * fechado pelo sistema no meio do evento, e o operador não deve ter que reconectar na mão.
 * Não age se o usuário já começou outra conexão (por exemplo, abrindo um link de pareamento).
 */
async function reconnectLastTake(knownTakes: KnownTake[]): Promise<void> {
  const last = knownTakes.reduce<KnownTake | null>((latest, take) => !latest || take.lastUsed > latest.lastUsed ? take : latest, null);
  if (!last) return;
  const token = await dependencies.storage.getToken(last.host, last.port).catch(() => null);
  if (!token || useTakeStore.getState().target) return;
  await useTakeStore.getState().reconnectKnown(last);
}

export const useTakeStore = create<TakeStore>((set, get) => ({
  status: 'disconnected',
  state: emptyTakeState,
  permissions: [],
  latencyMs: null,
  target: null,
  knownTakes: [],
  discoveredTakes: [],
  errorCode: null,
  errorMessage: null,
  toast: null,
  clientName: Device.deviceName || Device.modelName || 'Take Remoto',

  initialize: async () => {
    if (initialized) return;
    initialized = true;
    const knownTakes = await dependencies.storage.getKnownTakes();
    set({ knownTakes });
    get().startDiscovery();
    await reconnectLastTake(knownTakes);
  },

  connect: async (target) => {
    client?.disconnect();
    set({
      status: target.pairingCode && !target.token ? 'pairing' : 'connecting',
      target,
      state: emptyTakeState,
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
      void dependencies.storage.rememberTake({
        host: current.host,
        port: current.port,
        httpPort: current.httpPort,
        name: current.name || current.host,
        lastUsed: Date.now(),
      }).then((known) => { if (client === currentClient) set({ knownTakes: known }) });
    });
    await currentClient.connect(target);
  },

  connectByLink: async (url) => {
    const parsed = parseTakePairLink(url);
    if (!parsed.ok) {
      set({ errorCode: parsed.code, errorMessage: null });
      return false;
    }
    await get().connect({ ...parsed.target, pairingCode: parsed.target.code });
    return true;
  },

  reconnectKnown: async (take) => {
    await get().connect({ host: take.host, port: take.port, httpPort: take.httpPort, name: take.name });
  },

  forgetKnownTake: async (take) => {
    try {
      const knownTakes = await dependencies.storage.forgetTake(take.host, take.port);
      set({ knownTakes });
    } catch {
      set({ errorCode: 'storage_failed', errorMessage: null });
    }
  },

  renameKnownTake: async (take, name) => {
    try {
      const knownTakes = await dependencies.storage.renameTake(take.host, take.port, name);
      set({ knownTakes });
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
    discovery.start((discoveredTakes) => set({ discoveredTakes }), () => set({ errorCode: 'mdns_unavailable', errorMessage: null }));
  },

  stopDiscovery: () => discovery?.stop(),

  clearError: () => set({ errorCode: null, errorMessage: null }),

  dismissToast: () => {
    if (toastTimer) clearTimeout(toastTimer);
    toastTimer = null;
    set({ toast: null });
  },

  call: async (name, params) => {
    if (!client) throw new Error('O Take está desconectado.');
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
    if (!result.ok) throw new TakeSearchError(result.code, result.error ?? result.code ?? t.common.actionFailed);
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

export function showTakeToast(message: string): void {
  setToast(message);
}

export function clearTakeClientForTests(): void {
  client?.disconnect();
  client = null;
  discovery?.stop();
  discovery = null;
  initialized = false;
  if (toastTimer) clearTimeout(toastTimer);
  toastTimer = null;
}

export function configureTakeStoreDependencies(overrides: Partial<TakeStoreDependencies>): void {
  dependencies = { ...dependencies, ...overrides };
}

export function resetTakeStoreDependencies(): void {
  dependencies = defaultDependencies;
}
