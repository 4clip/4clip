import { create } from 'zustand';
import * as Device from 'expo-device';
import { TakeClient, type CallResult, type TakeSocket } from '../api/TakeClient';
import { emptyTakeState } from '../api/reducer';
import type { ConnectionStatus, Permission, TakeState, TakeTarget } from '../api/protocol';
import { createDiscovery, type DiscoveredTake, type Discovery } from '../discovery/Discovery';
import { parseTakePairLink } from '../pairing/parseTakeLink';
import {
  clearToken,
  getKnownTakes,
  getToken,
  rememberTake,
  saveToken,
  type KnownTake,
} from '../storage/takeStorage';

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
  disconnect: () => void;
  pauseForBackground: () => void;
  resumeFromBackground: () => Promise<void>;
  startDiscovery: () => void;
  stopDiscovery: () => void;
  clearError: () => void;
  dismissToast: () => void;
  call: (name: string, params?: Record<string, string | number | boolean>) => Promise<CallResult>;
  hasPermission: (permission: Permission) => boolean;
}

let client: TakeClient | null = null;
let discovery: Discovery | null = null;
let toastTimer: ReturnType<typeof setTimeout> | null = null;
let toastSequence = 0;
let initialized = false;

function setToast(message: string): void {
  toastSequence += 1;
  useTakeStore.setState({ toast: { id: toastSequence, message } });
  if (toastTimer) clearTimeout(toastTimer);
  toastTimer = setTimeout(() => useTakeStore.setState({ toast: null }), 3200);
}

function socketFactory(url: string): TakeSocket {
  return new WebSocket(url) as unknown as TakeSocket;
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
    const knownTakes = await getKnownTakes();
    set({ knownTakes });
    get().startDiscovery();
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
    const currentClient = new TakeClient({
      createSocket: socketFactory,
      storage: { getToken, saveToken, clearToken },
      clientName: get().clientName,
    });
    client = currentClient;
    currentClient.on('status', (status) => set({ status }));
    currentClient.on('permissions', (permissions) => set({ permissions }));
    currentClient.on('state', (state) => set({ state }));
    currentClient.on('latency', (latencyMs) => set({ latencyMs }));
    currentClient.on('error', ({ code, message }) => set({ errorCode: code, errorMessage: message }));
    currentClient.on('log', (message) => console.warn(message));
    currentClient.on('status', (status) => {
      if (status !== 'connected') return;
      const current = get().target;
      if (!current) return;
      void rememberTake({
        host: current.host,
        port: current.port,
        name: current.name || current.host,
        lastUsed: Date.now(),
      }).then((known) => set({ knownTakes: known }));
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
    await get().connect({ host: take.host, port: take.port, name: take.name });
  },

  disconnect: () => {
    client?.disconnect();
    client = null;
    set({ status: 'disconnected', permissions: [], latencyMs: null });
  },

  pauseForBackground: () => client?.pauseForBackground(),

  resumeFromBackground: async () => client?.resumeFromBackground(),

  startDiscovery: () => {
    if (!discovery) discovery = createDiscovery();
    discovery.start((discoveredTakes) => set({ discoveredTakes }), (error) => console.warn(error.message));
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
      const message = result.error || (result.code === 'forbidden' ? 'Este token não tem permissão.' : 'Não foi possível concluir a ação.');
      setToast(message);
    }
    return result;
  },

  hasPermission: (permission) => get().permissions.includes(permission),
}));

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
