import { FourclipClient, type SocketCloseEvent, type SocketMessageEvent, type FourclipSocket } from '../api/FourclipClient';
import type { FourclipState } from '../api/protocol';
import { emptyFourclipState } from '../api/reducer';

type SocketListener = (event: unknown) => void;

class FakeSocket implements FourclipSocket {
  readyState = 0;
  readonly sent: Record<string, unknown>[] = [];
  private readonly listeners = new Map<string, Set<SocketListener>>();

  addEventListener(event: 'open', listener: () => void): void;
  addEventListener(event: 'message', listener: (event: SocketMessageEvent) => void): void;
  addEventListener(event: 'close', listener: (event: SocketCloseEvent) => void): void;
  addEventListener(event: 'error', listener: (event: unknown) => void): void;
  addEventListener(event: 'open' | 'message' | 'close' | 'error', listener: unknown): void {
    const listeners = this.listeners.get(event) ?? new Set<SocketListener>();
    listeners.add(listener as SocketListener);
    this.listeners.set(event, listeners);
  }

  send(data: string): void {
    this.sent.push(JSON.parse(data) as Record<string, unknown>);
  }

  open(): void {
    this.readyState = 1;
    this.dispatch('open', undefined);
  }

  receive(message: Record<string, unknown>): void {
    this.dispatch('message', { data: JSON.stringify(message) } satisfies SocketMessageEvent);
  }

  close(code = 1000, reason = ''): void {
    if (this.readyState >= 2) return;
    this.readyState = 3;
    this.dispatch('close', { code, reason } satisfies SocketCloseEvent);
  }

  lastMessage(type: string): Record<string, unknown> | undefined {
    return [...this.sent].reverse().find((message) => message.type === type);
  }

  private dispatch(event: string, payload: unknown): void {
    for (const listener of this.listeners.get(event) ?? []) listener(payload);
  }
}

const fullState: Omit<FourclipState, 'hymn'> = {
  ...emptyFourclipState,
  program: { id: 3, number: 1, name: 'Câmera', kind: 'camera', state: 'program' },
  preview: null,
  inputs: [{ id: 3, number: 1, name: 'Câmera', kind: 'camera', state: 'program' }],
};

function createHarness(options: { token?: string | null; now?: () => number } = {}) {
  const sockets: FakeSocket[] = [];
  const storage = {
    getToken: jest.fn().mockResolvedValue(options.token ?? null),
    saveToken: jest.fn().mockResolvedValue(undefined),
    clearToken: jest.fn().mockResolvedValue(undefined),
  };
  const client = new FourclipClient({
    createSocket: jest.fn(() => {
      const socket = new FakeSocket();
      sockets.push(socket);
      return socket;
    }),
    storage,
    clientName: 'iPhone da Ana',
    now: options.now,
  });
  return { client, sockets, storage };
}

async function connectAndGreet(client: FourclipClient, sockets: FakeSocket[], token = 'stk_token') {
  await client.connect({ host: '192.168.0.10', port: 4600, httpPort: 4601, token });
  const socket = sockets[sockets.length - 1];
  socket.open();
  socket.receive({ type: 'hello', ok: true, server: '4clip', permissions: ['read', 'inputs', 'audio'] });
  const request = socket.lastMessage('state');
  socket.receive({ type: 'state', id: request?.id, state: fullState });
}

describe('FourclipClient', () => {
  const clients: FourclipClient[] = [];

  afterEach(() => {
    for (const client of clients.splice(0)) client.disconnect();
    jest.useRealTimers();
  });

  it('envia hello ao abrir, guarda permissões e pede o estado', async () => {
    const { client, sockets } = createHarness();
    clients.push(client);
    await client.connect({ host: '192.168.0.10', port: 4600, httpPort: 4601, token: 'stk_secret' });
    const socket = sockets[0];
    socket.open();
    expect(socket.sent[0]).toEqual({ type: 'hello', token: 'stk_secret', client: 'iPhone da Ana' });

    socket.receive({ type: 'hello', ok: true, permissions: ['read', 'inputs'] });
    expect(client.getPermissions()).toEqual(['read', 'inputs']);
    expect(socket.lastMessage('state')).toMatchObject({ type: 'state' });
    const request = socket.lastMessage('state');
    socket.receive({ type: 'state', id: request?.id, state: fullState });
    expect(client.getStatus()).toBe('connected');
    expect(client.getCurrentState().program?.id).toBe(3);
  });

  it('mostra falha quando o 4clip rejeita hello', async () => {
    const { client, sockets } = createHarness();
    clients.push(client);
    const failures: string[] = [];
    client.on('error', ({ code }) => failures.push(code));
    await client.connect({ host: 'fourclip.local', port: 4600, httpPort: 4601, token: 'stk_bad' });
    sockets[0].open();
    sockets[0].receive({ type: 'hello', ok: false, error: 'Token inválido.' });
    expect(failures).toContain('hello_failed');
    expect(client.getStatus()).toBe('disconnected');
  });

  it('pareia e envia hello na mesma conexão depois de guardar o token', async () => {
    const { client, sockets, storage } = createHarness();
    clients.push(client);
    await client.connect({ host: '192.168.0.10', port: 4600, httpPort: 4601, pairingCode: '482 913' });
    const socket = sockets[0];
    socket.open();
    expect(socket.sent[0]).toMatchObject({ type: 'pair', code: '482913', client: 'iPhone da Ana' });
    const pairId = socket.sent[0].id;
    socket.receive({ type: 'paired', id: pairId, token: 'stk_paired', permissions: ['read', 'inputs'] });
    await Promise.resolve();
    expect(storage.saveToken).toHaveBeenCalledWith('192.168.0.10', 4600, 'stk_paired');
    expect(socket.sent.at(-1)).toEqual({ type: 'hello', token: 'stk_paired', client: 'iPhone da Ana' });
    socket.receive({ type: 'hello', ok: true, permissions: ['read', 'inputs'] });
    expect(socket.lastMessage('state')).toBeDefined();
  });

  it.each(['invalid_code', 'code_expired', 'too_many_attempts', 'pairing_failed'])('expõe erro de pareamento %s', async (code) => {
    const { client, sockets } = createHarness();
    clients.push(client);
    const errors: string[] = [];
    client.on('error', (error) => errors.push(error.code));
    await client.connect({ host: '192.168.0.10', port: 4600, httpPort: 4601, pairingCode: '482913' });
    sockets[0].open();
    sockets[0].receive({ type: 'error', code });
    expect(errors).toContain(code);
    expect(client.getStatus()).toBe('disconnected');
  });

  it('casa os resultados pelo id da chamada', async () => {
    const { client, sockets } = createHarness();
    clients.push(client);
    await connectAndGreet(client, sockets);
    const first = client.call('PreviewInput', { input: 'id:3' });
    const second = client.call('CutDirect', { input: 'id:3' });
    const requests = sockets[0].sent.filter((message) => message.type === 'function');
    sockets[0].receive({ type: 'result', id: requests[1].id, ok: false, code: 'forbidden' });
    sockets[0].receive({ type: 'result', id: requests[0].id, ok: true });
    await expect(first).resolves.toEqual({ ok: true });
    await expect(second).resolves.toEqual({ ok: false, code: 'forbidden' });
  });

  it('devolve os campos adicionais do resultado de uma função', async () => {
    const { client, sockets } = createHarness();
    clients.push(client);
    await connectAndGreet(client, sockets);
    const search = client.call('HymnSearch', { query: 'graca', limit: 20 });
    const request = sockets[0].lastMessage('function');
    const results = [{ hymnal: 'Harpa Cristã', number: 12, title: 'Graça Excelsa' }];
    sockets[0].receive({ type: 'result', id: request?.id, ok: true, results });
    await expect(search).resolves.toEqual({ ok: true, results });
  });

  it('aplica eventos que chegam antes do resultado da função', async () => {
    const { client, sockets } = createHarness();
    clients.push(client);
    await connectAndGreet(client, sockets);
    const command = client.call('CutDirect', { input: 'id:3' });
    const id = sockets[0].lastMessage('function')?.id;
    sockets[0].receive({ type: 'event', event: 'program', data: { input: { id: 7, number: 4, name: 'Slides', kind: 'slides' } } });
    expect(client.getCurrentState().program?.id).toBe(7);
    sockets[0].receive({ type: 'result', id, ok: true });
    await expect(command).resolves.toMatchObject({ ok: true });
  });

  it('usa espera crescente para novas tentativas de conexão', async () => {
    jest.useFakeTimers();
    const { client, sockets } = createHarness();
    clients.push(client);
    await client.connect({ host: 'fourclip.local', port: 4600, httpPort: 4601, token: 'stk_token' });
    sockets[0].open();
    sockets[0].close(1001, 'servidor desligado');

    const delays = [500, 1000, 2000, 5000, 5000];
    for (const delay of delays) {
      const before = sockets.length;
      jest.advanceTimersByTime(delay - 1);
      expect(sockets).toHaveLength(before);
      jest.advanceTimersByTime(1);
      expect(sockets).toHaveLength(before + 1);
      sockets.at(-1)?.close(1001, 'servidor desligado');
    }
  });

  it('não tenta reconectar após fechamento 4000', async () => {
    jest.useFakeTimers();
    const { client, sockets } = createHarness();
    clients.push(client);
    await connectAndGreet(client, sockets);
    sockets[0].close(4000, 'operador desconectou');
    jest.advanceTimersByTime(10000);
    expect(sockets).toHaveLength(1);
    expect(client.getStatus()).toBe('disconnected');
  });

  it('apaga o token e encerra após fechamento 4001', async () => {
    const { client, sockets, storage } = createHarness();
    clients.push(client);
    await connectAndGreet(client, sockets);
    sockets[0].close(4001, 'token revogado');
    await Promise.resolve();
    expect(storage.clearToken).toHaveBeenCalledWith('192.168.0.10', 4600);
    expect(client.getStatus()).toBe('disconnected');
  });

  it('reconecta depois de fechamento 1001 e pede o estado novo', async () => {
    jest.useFakeTimers();
    const { client, sockets } = createHarness();
    clients.push(client);
    await connectAndGreet(client, sockets);
    sockets[0].close(1001, '4clip encerrando');
    jest.advanceTimersByTime(500);
    const nextSocket = sockets[1];
    nextSocket.open();
    nextSocket.receive({ type: 'hello', ok: true, permissions: ['read', 'inputs'] });
    expect(nextSocket.lastMessage('state')).toBeDefined();
    expect(client.getStatus()).toBe('reconnecting');
    nextSocket.receive({ type: 'state', id: nextSocket.lastMessage('state')?.id, state: { ...fullState, program: null, inputs: [] } });
    expect(client.getStatus()).toBe('connected');
    expect(client.getCurrentState().program).toBeNull();
  });

  it('tenta novamente com intervalo longo após fechamento 4003', async () => {
    jest.useFakeTimers();
    const { client, sockets } = createHarness();
    clients.push(client);
    await connectAndGreet(client, sockets);
    sockets[0].close(4003, 'limite de clientes');
    jest.advanceTimersByTime(4999);
    expect(sockets).toHaveLength(1);
    jest.advanceTimersByTime(1);
    expect(sockets).toHaveLength(2);
  });

  it('registra o código 1009 como incompatibilidade de protocolo sem reconectar', async () => {
    jest.useFakeTimers();
    const { client, sockets } = createHarness();
    clients.push(client);
    const logs: string[] = [];
    client.on('log', (message) => logs.push(message));
    await connectAndGreet(client, sockets);
    sockets[0].close(1009, 'mensagem grande');
    jest.advanceTimersByTime(10000);
    expect(logs.join(' ')).toContain('1009');
    expect(sockets).toHaveLength(1);
  });

  it('mede ping/pong e tenta reconectar quando o pong expira', async () => {
    jest.useFakeTimers();
    jest.setSystemTime(1000);
    const { client, sockets } = createHarness({ now: () => Date.now() });
    clients.push(client);
    await connectAndGreet(client, sockets);
    const latencies: (number | null)[] = [];
    client.on('latency', (latency) => latencies.push(latency));
    jest.advanceTimersByTime(5000);
    const ping = sockets[0].lastMessage('ping');
    jest.advanceTimersByTime(125);
    sockets[0].receive({ type: 'pong', id: ping?.id });
    expect(latencies).toEqual([125]);

    jest.advanceTimersByTime(5000);
    jest.advanceTimersByTime(10000);
    expect(client.getStatus()).toBe('reconnecting');
    jest.advanceTimersByTime(500);
    expect(sockets).toHaveLength(2);
  });

  it('reconecta sem esperar o close quando o pong não chega (Wi-Fi caído)', async () => {
    jest.useFakeTimers();
    const { client, sockets } = createHarness();
    clients.push(client);
    await connectAndGreet(client, sockets);
    const dead = sockets[0];
    dead.close = () => undefined;
    jest.advanceTimersByTime(5000 + 10000);
    expect(client.getStatus()).toBe('reconnecting');
    jest.advanceTimersByTime(500);
    expect(sockets).toHaveLength(2);
  });
});
