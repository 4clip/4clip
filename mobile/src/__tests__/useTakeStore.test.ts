/* eslint-disable import/first */
jest.mock('expo-device', () => ({ deviceName: 'iPhone de teste', modelName: 'iPhone' }));
jest.mock('expo-localization', () => ({ getLocales: () => [{ languageTag: 'pt-BR', languageCode: 'pt' }] }));
jest.mock('expo-secure-store', () => ({
  AFTER_FIRST_UNLOCK: 'AFTER_FIRST_UNLOCK',
  getItemAsync: jest.fn().mockResolvedValue(null),
  setItemAsync: jest.fn().mockResolvedValue(undefined),
  deleteItemAsync: jest.fn().mockResolvedValue(undefined),
}));

import { TakeClient, type SocketCloseEvent, type SocketMessageEvent, type TakeClientOptions, type TakeSocket } from '../api/TakeClient';
import { emptyTakeState } from '../api/reducer';
import type { KnownTake } from '../storage/takeStorage';
import {
  clearTakeClientForTests,
  configureTakeStoreDependencies,
  resetTakeStoreDependencies,
  useTakeStore,
} from '../store/useTakeStore';

type Listener = (event: unknown) => void;

class FakeSocket implements TakeSocket {
  readyState = 0;
  readonly sent: Record<string, unknown>[] = [];
  private listeners = new Map<string, Set<Listener>>();

  addEventListener(event: 'open', listener: () => void): void;
  addEventListener(event: 'message', listener: (event: SocketMessageEvent) => void): void;
  addEventListener(event: 'close', listener: (event: SocketCloseEvent) => void): void;
  addEventListener(event: 'error', listener: (event: unknown) => void): void;
  addEventListener(event: 'open' | 'message' | 'close' | 'error', listener: unknown): void {
    const listeners = this.listeners.get(event) ?? new Set<Listener>();
    listeners.add(listener as Listener);
    this.listeners.set(event, listeners);
  }

  send(data: string): void { this.sent.push(JSON.parse(data) as Record<string, unknown>) }
  open(): void { this.readyState = 1; this.dispatch('open', undefined) }
  receive(message: Record<string, unknown>): void { this.dispatch('message', { data: JSON.stringify(message) }) }
  close(code = 1000, reason = ''): void {
    if (this.readyState >= 2) return;
    this.readyState = 3;
    this.dispatch('close', { code, reason });
  }
  last(type: string): Record<string, unknown> | undefined { return [...this.sent].reverse().find((item) => item.type === type) }
  private dispatch(event: string, value: unknown): void { for (const listener of this.listeners.get(event) ?? []) listener(value) }
}

describe('useTakeStore', () => {
  const sockets: FakeSocket[] = [];
  const known: KnownTake = { name: 'Take da sala', host: '192.168.0.10', port: 4600, httpPort: 4601, lastUsed: 1 };
  const storage = {
    getToken: jest.fn().mockResolvedValue(null),
    saveToken: jest.fn().mockResolvedValue(undefined),
    clearToken: jest.fn().mockResolvedValue(undefined),
    getKnownTakes: jest.fn().mockResolvedValue([]),
    rememberTake: jest.fn().mockResolvedValue([known]),
    forgetTake: jest.fn().mockResolvedValue([]),
    renameTake: jest.fn().mockResolvedValue([known]),
  };

  beforeEach(() => {
    sockets.length = 0;
    configureTakeStoreDependencies({
      storage,
      createDiscovery: () => ({ start: (onChange) => onChange([]), stop: jest.fn() }),
      createClient: (options: TakeClientOptions) => new TakeClient({
        ...options,
        createSocket: () => {
          const socket = new FakeSocket();
          sockets.push(socket);
          return socket;
        },
      }),
    });
    useTakeStore.setState({
      status: 'disconnected', state: emptyTakeState, permissions: [], latencyMs: null, target: null,
      knownTakes: [], discoveredTakes: [], errorCode: null, errorMessage: null, toast: null,
    });
    jest.clearAllMocks();
  });

  afterEach(() => {
    clearTakeClientForTests();
    resetTakeStoreDependencies();
    jest.useRealTimers();
  });

  async function connectAndGreet(): Promise<FakeSocket> {
    await useTakeStore.getState().connect({ host: known.host, port: known.port, httpPort: known.httpPort, token: 'stk_test' });
    const socket = sockets.at(-1)!;
    socket.open();
    socket.receive({ type: 'hello', ok: true, permissions: ['read', 'inputs'] });
    const request = socket.last('state');
    socket.receive({ type: 'state', id: request?.id, state: emptyTakeState });
    return socket;
  }

  it('substitui o cliente anterior ao conectar outro Take', async () => {
    await connectAndGreet();
    const previous = sockets[0];
    await useTakeStore.getState().connect({ host: '192.168.0.11', port: 4600, httpPort: 4601, token: 'stk_next' });
    expect(previous.readyState).toBe(3);
    expect(sockets).toHaveLength(2);
    expect(useTakeStore.getState().target?.host).toBe('192.168.0.11');
  });

  it('transforma erro de result em aviso curto', async () => {
    const socket = await connectAndGreet();
    const command = useTakeStore.getState().call('Cut');
    socket.receive({ type: 'result', id: socket.last('function')?.id, ok: false, error: 'Transição em andamento.' });
    await command;
    expect(useTakeStore.getState().toast?.message).toBe('Transição em andamento.');
  });

  it('busca hinos pela API com limite padrão e devolve resultados tipados', async () => {
    const socket = await connectAndGreet();
    const search = useTakeStore.getState().searchHymns('graca');
    expect(socket.last('function')).toMatchObject({ name: 'HymnSearch', params: { query: 'graca', limit: 20 } });
    const results = [{ hymnal: 'Harpa Cristã', number: 12, title: 'Graça Excelsa' }];
    socket.receive({ type: 'result', id: socket.last('function')?.id, ok: true, results });
    await expect(search).resolves.toEqual(results);
  });

  it('mostra o texto de permissão para result forbidden', async () => {
    const socket = await connectAndGreet();
    const command = useTakeStore.getState().call('Cut');
    socket.receive({ type: 'result', id: socket.last('function')?.id, ok: false, code: 'forbidden' });
    await command;
    expect(useTakeStore.getState().toast?.message).toBe('Sem permissão para executar esta ação.');
  });

  it('não conecta quando o link é inválido', async () => {
    await expect(useTakeStore.getState().connectByLink('take://invalid')).resolves.toBe(false);
    expect(sockets).toHaveLength(0);
    expect(useTakeStore.getState().errorCode).toBe('invalid_link');
  });

  it('adiciona um Take à lista depois que conecta', async () => {
    await connectAndGreet();
    await Promise.resolve();
    expect(storage.rememberTake).toHaveBeenCalledWith(expect.objectContaining({ host: known.host, port: known.port }));
    expect(useTakeStore.getState().knownTakes).toEqual([known]);
  });

  it('prioriza a porta HTTP recebida no state e atualiza o Take conhecido', async () => {
    await useTakeStore.getState().connect({ host: known.host, port: known.port, httpPort: known.httpPort, token: 'stk_test' });
    const socket = sockets.at(-1)!;
    socket.open();
    socket.receive({ type: 'hello', ok: true, permissions: ['read'], host: 'Take identificado', httpPort: null, wsPort: known.port });
    const request = socket.last('state');
    socket.receive({ type: 'state', id: request?.id, state: { ...emptyTakeState, host: 'Take identificado', httpPort: 4700, wsPort: known.port } });
    await Promise.resolve();
    expect(useTakeStore.getState().target).toMatchObject({ name: 'Take identificado', httpPort: 4700 });
    expect(storage.rememberTake).toHaveBeenCalledWith(expect.objectContaining({ name: 'Take identificado', httpPort: 4700 }));
  });

  it('consulta permissões pelo estado atual do store', async () => {
    await connectAndGreet();
    expect(useTakeStore.getState().hasPermission('inputs')).toBe(true);
    expect(useTakeStore.getState().hasPermission('audio')).toBe(false);
  });

  it('reconecta ao último Take usado ao abrir o app quando há token salvo', async () => {
    const older: KnownTake = { ...known, host: '192.168.0.20', lastUsed: 1 };
    const latest: KnownTake = { ...known, host: '192.168.0.21', lastUsed: 5 };
    storage.getKnownTakes.mockResolvedValueOnce([older, latest]);
    storage.getToken.mockResolvedValueOnce('stk_salvo');
    await useTakeStore.getState().initialize();
    expect(storage.getToken).toHaveBeenCalledWith('192.168.0.21', 4600);
    expect(sockets).toHaveLength(1);
    expect(useTakeStore.getState().target?.host).toBe('192.168.0.21');
  });

  it('não reconecta sozinho ao abrir o app sem token salvo', async () => {
    storage.getKnownTakes.mockResolvedValueOnce([known]);
    await useTakeStore.getState().initialize();
    expect(sockets).toHaveLength(0);
    expect(useTakeStore.getState().status).toBe('disconnected');
  });
});
