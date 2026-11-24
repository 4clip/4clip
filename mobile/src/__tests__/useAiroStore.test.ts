/* eslint-disable import/first */
jest.mock('expo-device', () => ({ deviceName: 'iPhone de teste', modelName: 'iPhone' }));
jest.mock('expo-localization', () => ({ getLocales: () => [{ languageTag: 'pt-BR', languageCode: 'pt' }] }));
jest.mock('expo-secure-store', () => ({
  AFTER_FIRST_UNLOCK: 'AFTER_FIRST_UNLOCK',
  getItemAsync: jest.fn().mockResolvedValue(null),
  setItemAsync: jest.fn().mockResolvedValue(undefined),
  deleteItemAsync: jest.fn().mockResolvedValue(undefined),
}));

import { AiroClient, type SocketCloseEvent, type SocketMessageEvent, type AiroClientOptions, type AiroSocket } from '../api/AiroClient';
import { emptyAiroState } from '../api/reducer';
import type { KnownAiro } from '../storage/airoStorage';
import {
  clearAiroClientForTests,
  configureAiroStoreDependencies,
  resetAiroStoreDependencies,
  useAiroStore,
} from '../store/useAiroStore';

type Listener = (event: unknown) => void;

class FakeSocket implements AiroSocket {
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

describe('useAiroStore', () => {
  const sockets: FakeSocket[] = [];
  const known: KnownAiro = { name: 'Airo da sala', host: '192.168.0.10', port: 4600, httpPort: 4601, lastUsed: 1 };
  const storage = {
    getToken: jest.fn().mockResolvedValue(null),
    saveToken: jest.fn().mockResolvedValue(undefined),
    clearToken: jest.fn().mockResolvedValue(undefined),
    getKnownAiros: jest.fn().mockResolvedValue([]),
    rememberAiro: jest.fn().mockResolvedValue([known]),
    forgetAiro: jest.fn().mockResolvedValue([]),
    renameAiro: jest.fn().mockResolvedValue([known]),
  };

  beforeEach(() => {
    sockets.length = 0;
    configureAiroStoreDependencies({
      storage,
      createDiscovery: () => ({ start: (onChange) => onChange([]), stop: jest.fn() }),
      createClient: (options: AiroClientOptions) => new AiroClient({
        ...options,
        createSocket: () => {
          const socket = new FakeSocket();
          sockets.push(socket);
          return socket;
        },
      }),
    });
    useAiroStore.setState({
      status: 'disconnected', state: emptyAiroState, permissions: [], latencyMs: null, target: null,
      knownAiros: [], discoveredAiros: [], errorCode: null, errorMessage: null, toast: null,
    });
    jest.clearAllMocks();
  });

  afterEach(() => {
    clearAiroClientForTests();
    resetAiroStoreDependencies();
    jest.useRealTimers();
  });

  async function connectAndGreet(): Promise<FakeSocket> {
    await useAiroStore.getState().connect({ host: known.host, port: known.port, httpPort: known.httpPort, token: 'stk_test' });
    const socket = sockets.at(-1)!;
    socket.open();
    socket.receive({ type: 'hello', ok: true, permissions: ['read', 'inputs'] });
    const request = socket.last('state');
    socket.receive({ type: 'state', id: request?.id, state: emptyAiroState });
    return socket;
  }

  it('substitui o cliente anterior ao conectar outro Airo', async () => {
    await connectAndGreet();
    const previous = sockets[0];
    await useAiroStore.getState().connect({ host: '192.168.0.11', port: 4600, httpPort: 4601, token: 'stk_next' });
    expect(previous.readyState).toBe(3);
    expect(sockets).toHaveLength(2);
    expect(useAiroStore.getState().target?.host).toBe('192.168.0.11');
  });

  it('transforma erro de result em aviso curto', async () => {
    const socket = await connectAndGreet();
    const command = useAiroStore.getState().call('Cut');
    socket.receive({ type: 'result', id: socket.last('function')?.id, ok: false, error: 'Transição em andamento.' });
    await command;
    expect(useAiroStore.getState().toast?.message).toBe('Transição em andamento.');
  });

  it('busca hinos pela API com limite padrão e devolve resultados tipados', async () => {
    const socket = await connectAndGreet();
    const search = useAiroStore.getState().searchHymns('graca');
    expect(socket.last('function')).toMatchObject({ name: 'HymnSearch', params: { query: 'graca', limit: 20 } });
    const results = [{ hymnal: 'Harpa Cristã', number: 12, title: 'Graça Excelsa' }];
    socket.receive({ type: 'result', id: socket.last('function')?.id, ok: true, results });
    await expect(search).resolves.toEqual(results);
  });

  it('mostra o texto de permissão para result forbidden', async () => {
    const socket = await connectAndGreet();
    const command = useAiroStore.getState().call('Cut');
    socket.receive({ type: 'result', id: socket.last('function')?.id, ok: false, code: 'forbidden' });
    await command;
    expect(useAiroStore.getState().toast?.message).toBe('Sem permissão para executar esta ação.');
  });

  it('não conecta quando o link é inválido', async () => {
    await expect(useAiroStore.getState().connectByLink('airo://invalid')).resolves.toBe(false);
    expect(sockets).toHaveLength(0);
    expect(useAiroStore.getState().errorCode).toBe('invalid_link');
  });

  it('adiciona um Airo à lista depois que conecta', async () => {
    await connectAndGreet();
    await Promise.resolve();
    expect(storage.rememberAiro).toHaveBeenCalledWith(expect.objectContaining({ host: known.host, port: known.port }));
    expect(useAiroStore.getState().knownAiros).toEqual([known]);
  });

  it('prioriza a porta HTTP recebida no state e atualiza o Airo conhecido', async () => {
    await useAiroStore.getState().connect({ host: known.host, port: known.port, httpPort: known.httpPort, token: 'stk_test' });
    const socket = sockets.at(-1)!;
    socket.open();
    socket.receive({ type: 'hello', ok: true, permissions: ['read'], host: 'Airo identificado', httpPort: null, wsPort: known.port });
    const request = socket.last('state');
    socket.receive({ type: 'state', id: request?.id, state: { ...emptyAiroState, host: 'Airo identificado', httpPort: 4700, wsPort: known.port } });
    await Promise.resolve();
    expect(useAiroStore.getState().target).toMatchObject({ name: 'Airo identificado', httpPort: 4700 });
    expect(storage.rememberAiro).toHaveBeenCalledWith(expect.objectContaining({ name: 'Airo identificado', httpPort: 4700 }));
  });

  it('consulta permissões pelo estado atual do store', async () => {
    await connectAndGreet();
    expect(useAiroStore.getState().hasPermission('inputs')).toBe(true);
    expect(useAiroStore.getState().hasPermission('audio')).toBe(false);
  });

  it('reconecta ao último Airo usado ao abrir o app quando há token salvo', async () => {
    const older: KnownAiro = { ...known, host: '192.168.0.20', lastUsed: 1 };
    const latest: KnownAiro = { ...known, host: '192.168.0.21', lastUsed: 5 };
    storage.getKnownAiros.mockResolvedValueOnce([older, latest]);
    storage.getToken.mockResolvedValueOnce('stk_salvo');
    await useAiroStore.getState().initialize();
    expect(storage.getToken).toHaveBeenCalledWith('192.168.0.21', 4600);
    expect(sockets).toHaveLength(1);
    expect(useAiroStore.getState().target?.host).toBe('192.168.0.21');
  });

  it('não reconecta sozinho ao abrir o app sem token salvo', async () => {
    storage.getKnownAiros.mockResolvedValueOnce([known]);
    await useAiroStore.getState().initialize();
    expect(sockets).toHaveLength(0);
    expect(useAiroStore.getState().status).toBe('disconnected');
  });
});
