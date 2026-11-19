import { emptyTakeState, reduceTakeState } from './reducer';
import type {
  ConnectionStatus,
  Permission,
  TakeEvent,
  TakeServerMessage,
  TakeState,
  TakeTarget,
} from './protocol';

export interface SocketMessageEvent {
  data: unknown;
}

export interface SocketCloseEvent {
  code: number;
  reason?: string;
}

export interface TakeSocket {
  readyState: number;
  send(data: string): void;
  close(code?: number, reason?: string): void;
  addEventListener(event: 'open', listener: () => void): void;
  addEventListener(event: 'message', listener: (event: SocketMessageEvent) => void): void;
  addEventListener(event: 'close', listener: (event: SocketCloseEvent) => void): void;
  addEventListener(event: 'error', listener: (event: unknown) => void): void;
}

export interface TakeClientStorage {
  getToken(host: string, port: number): Promise<string | null>;
  saveToken(host: string, port: number, token: string): Promise<void>;
  clearToken(host: string, port: number): Promise<void>;
}

export interface TakeClientOptions {
  createSocket: (url: string) => TakeSocket;
  storage: TakeClientStorage;
  clientName: string;
  now?: () => number;
}

export interface CallResult {
  ok: boolean;
  code?: string;
  error?: string;
}

export interface TakeClientEvents {
  status: ConnectionStatus;
  permissions: Permission[];
  state: TakeState;
  event: TakeEvent;
  latency: number | null;
  serverInfo: { projectName?: string; computerName?: string };
  error: { code: string; message?: string };
  log: string;
}

type EventName = keyof TakeClientEvents;
type Listener<T> = (payload: T) => void;

interface PendingRequest {
  resolve: (value: unknown) => void;
  reject: (error: Error) => void;
  timer: ReturnType<typeof setTimeout>;
  kind: 'function' | 'state';
}

interface PendingPing {
  sentAt: number;
  timer: ReturnType<typeof setTimeout>;
}

const RECONNECT_DELAYS = [500, 1000, 2000, 5000];
const REQUEST_TIMEOUT_MS = 10000;
const PING_INTERVAL_MS = 5000;
const PING_TIMEOUT_MS = 10000;

export class TakeClient {
  private readonly listeners = new Map<EventName, Set<Listener<never>>>();
  private readonly pending = new Map<string, PendingRequest>();
  private readonly pings = new Map<string, PendingPing>();
  private socket: TakeSocket | null = null;
  private target: TakeTarget | null = null;
  private token: string | null = null;
  private permissions: Permission[] = [];
  private state: TakeState = emptyTakeState;
  private status: ConnectionStatus = 'disconnected';
  private reconnectAttempt = 0;
  private nextId = 0;
  private generation = 0;
  private reconnectTimer: ReturnType<typeof setTimeout> | null = null;
  private pingInterval: ReturnType<typeof setInterval> | null = null;
  private manualDisconnect = true;
  private backgroundPaused = false;
  private pairingId: string | null = null;
  private readonly now: () => number;

  constructor(private readonly options: TakeClientOptions) {
    this.now = options.now ?? Date.now;
  }

  on<K extends EventName>(event: K, listener: Listener<TakeClientEvents[K]>): () => void {
    let listeners = this.listeners.get(event);
    if (!listeners) {
      listeners = new Set();
      this.listeners.set(event, listeners);
    }
    listeners.add(listener as Listener<never>);
    return () => listeners?.delete(listener as Listener<never>);
  }

  getStatus(): ConnectionStatus {
    return this.status;
  }

  getPermissions(): Permission[] {
    return [...this.permissions];
  }

  getCurrentState(): TakeState {
    return this.state;
  }

  async connect(target: TakeTarget): Promise<void> {
    this.cancelReconnect();
    this.manualDisconnect = false;
    this.backgroundPaused = false;
    this.reconnectAttempt = 0;
    this.target = target;
    this.token = target.token ?? (target.pairingCode ? null : await this.options.storage.getToken(target.host, target.port));
    await this.openSocket(false);
  }

  disconnect(): void {
    this.manualDisconnect = true;
    this.backgroundPaused = false;
    this.cancelReconnect();
    this.clearHeartbeat();
    this.rejectPending(new Error('Conexão encerrada.'));
    this.status = 'disconnected';
    this.emit('status', this.status);
    const socket = this.socket;
    this.socket = null;
    if (socket && socket.readyState < 2) socket.close(4000, 'operator disconnect');
  }

  pauseForBackground(): void {
    if (!this.target || this.status === 'disconnected' || this.backgroundPaused) return;
    this.backgroundPaused = true;
    this.cancelReconnect();
    this.clearHeartbeat();
    this.rejectPending(new Error('App em segundo plano.'));
    this.status = 'disconnected';
    this.emit('status', this.status);
    const socket = this.socket;
    this.socket = null;
    if (socket && socket.readyState < 2) socket.close(4000, 'app background');
  }

  async resumeFromBackground(): Promise<void> {
    if (!this.backgroundPaused || !this.target) return;
    this.backgroundPaused = false;
    await this.openSocket(true);
  }

  async call(name: string, params?: Record<string, string | number | boolean>): Promise<CallResult> {
    if (this.status !== 'connected') throw new Error('O Take está desconectado.');
    const id = this.id();
    return new Promise<CallResult>((resolve, reject) => {
      const timer = setTimeout(() => {
        this.pending.delete(id);
        reject(new Error('O Take não respondeu a tempo.'));
      }, REQUEST_TIMEOUT_MS);
      this.pending.set(id, { resolve: (value) => resolve(value as CallResult), reject, timer, kind: 'function' });
      this.send({ type: 'function', id, name, ...(params ? { params } : {}) });
    });
  }

  async requestState(): Promise<TakeState> {
    if (this.status !== 'connected') throw new Error('O Take está desconectado.');
    const id = this.id();
    return new Promise<TakeState>((resolve, reject) => {
      const timer = setTimeout(() => {
        this.pending.delete(id);
        reject(new Error('O Take não respondeu ao estado.'));
      }, REQUEST_TIMEOUT_MS);
      this.pending.set(id, { resolve: (value) => resolve(value as TakeState), reject, timer, kind: 'state' });
      this.send({ type: 'state', id });
    });
  }

  private async openSocket(reconnecting: boolean): Promise<void> {
    if (!this.target || this.manualDisconnect || this.backgroundPaused) return;
    this.generation += 1;
    const generation = this.generation;
    this.clearHeartbeat();
    this.setStatus(reconnecting ? 'reconnecting' : this.target.pairingCode && !this.token ? 'pairing' : 'connecting');
    const host = this.target.host.includes(':') && !this.target.host.startsWith('[') ? `[${this.target.host}]` : this.target.host;
    let socket: TakeSocket;
    try {
      socket = this.options.createSocket(`ws://${host}:${this.target.port}`);
    } catch (error) {
      this.emitError('connection_failed', error instanceof Error ? error.message : undefined);
      this.scheduleReconnect();
      return;
    }
    this.socket = socket;

    socket.addEventListener('open', () => {
      if (generation !== this.generation || this.socket !== socket) return;
      if (this.token) {
        this.send({ type: 'hello', token: this.token, client: this.options.clientName });
      } else if (this.target?.pairingCode) {
        const id = this.id();
        this.pairingId = id;
        this.setStatus('pairing');
        this.send({ type: 'pair', id, code: this.target.pairingCode.replace(/\s/g, ''), client: this.options.clientName });
      } else {
        this.emitError('missing_token');
        this.disconnect();
      }
    });
    socket.addEventListener('message', (event) => {
      if (generation === this.generation && this.socket === socket) this.handleMessage(event.data);
    });
    socket.addEventListener('close', (event) => {
      if (generation === this.generation) this.handleClose(event);
    });
    socket.addEventListener('error', () => {
      if (generation === this.generation) this.emitError('network_error');
    });
  }

  private handleMessage(raw: unknown): void {
    let message: TakeServerMessage;
    try {
      message = JSON.parse(typeof raw === 'string' ? raw : String(raw)) as TakeServerMessage;
    } catch {
      this.emit('log', 'Mensagem WebSocket inválida recebida.');
      return;
    }

    switch (message.type) {
      case 'paired':
        if (message.id !== this.pairingId || !this.target) return;
        this.token = message.token;
        void this.options.storage.saveToken(this.target.host, this.target.port, message.token).then(() => {
          this.send({ type: 'hello', token: message.token, client: this.options.clientName });
        }).catch((error: unknown) => {
          this.emitError('token_save_failed', error instanceof Error ? error.message : undefined);
          this.disconnect();
        });
        return;
      case 'hello':
        if (!message.ok) {
          this.emitError('hello_failed', 'error' in message ? message.error : undefined);
          this.disconnect();
          return;
        }
        this.permissions = message.permissions ?? [];
            this.emit('permissions', [...this.permissions]);
        this.state = {
          ...this.state,
          ...(message.projectName ? { projectName: message.projectName } : {}),
          ...(message.computerName ? { computerName: message.computerName } : {}),
        };
        this.emit('state', this.state);
        this.emit('serverInfo', {
          ...(message.projectName ? { projectName: message.projectName } : {}),
          ...(message.computerName ? { computerName: message.computerName } : {}),
        });
        void this.requestStateInternal().catch((error: unknown) => {
          this.emit('log', String(error));
          this.abandonSocket();
        });
        this.startHeartbeat();
        return;
      case 'result': {
        const pending = this.pending.get(String(message.id));
        if (!pending || pending.kind !== 'function') return;
        clearTimeout(pending.timer);
        this.pending.delete(String(message.id));
        pending.resolve({ ok: message.ok, ...(message.code ? { code: message.code } : {}), ...(message.error ? { error: message.error } : {}) });
        return;
      }
      case 'state': {
        this.state = reduceTakeState(this.state, message);
        this.emit('state', this.state);
        if (this.status === 'connecting' || this.status === 'pairing' || this.status === 'reconnecting') {
          this.reconnectAttempt = 0;
          this.setStatus('connected');
        }
        if (message.id) {
          const pending = this.pending.get(String(message.id));
          if (pending?.kind === 'state') {
            clearTimeout(pending.timer);
            this.pending.delete(String(message.id));
            pending.resolve(this.state);
          }
        }
        return;
      }
      case 'event':
        this.state = reduceTakeState(this.state, message);
        this.emit('event', message);
        this.emit('state', this.state);
        return;
      case 'pong': {
        const ping = this.pings.get(String(message.id));
        if (!ping) return;
        clearTimeout(ping.timer);
        this.pings.delete(String(message.id));
        this.emit('latency', Math.max(0, this.now() - ping.sentAt));
        return;
      }
      case 'error':
        this.emitError(message.code, message.error);
        if (
          this.status === 'pairing'
          && ['invalid_code', 'code_expired', 'too_many_attempts', 'pairing_failed'].includes(message.code)
        ) {
          this.disconnect();
        }
        return;
    }
  }

  private handleClose(event: SocketCloseEvent): void {
    this.socket = null;
    this.clearHeartbeat();
    this.rejectPending(new Error('Conexão com o Take interrompida.'));

    if (this.manualDisconnect || this.backgroundPaused) return;

    switch (event.code) {
      case 4000:
        this.emitError('operator_disconnected', event.reason);
        this.manualDisconnect = true;
        this.setStatus('disconnected');
        return;
      case 4001:
        if (this.target) void this.options.storage.clearToken(this.target.host, this.target.port);
        this.token = null;
        this.emitError('token_invalid', event.reason);
        this.manualDisconnect = true;
        this.setStatus('disconnected');
        return;
      case 4003:
        this.emitError('client_limit', event.reason);
        this.scheduleReconnect(5000);
        return;
      case 1009:
        this.emit('log', 'O Take encerrou a conexão com o código 1009; verifique o protocolo da mensagem.');
        this.emitError('protocol_bug', event.reason);
        this.manualDisconnect = true;
        this.setStatus('disconnected');
        return;
      case 1001:
        this.scheduleReconnect();
        return;
      default:
        this.scheduleReconnect();
    }
  }

  private startHeartbeat(): void {
    this.clearHeartbeat();
    this.pingInterval = setInterval(() => {
      if (this.status !== 'connected') return;
      const id = this.id();
      const timer = setTimeout(() => {
        this.pings.delete(id);
        this.emitError('ping_timeout');
        this.abandonSocket();
      }, PING_TIMEOUT_MS);
      this.pings.set(id, { sentAt: this.now(), timer });
      this.send({ type: 'ping', id });
    }, PING_INTERVAL_MS);
  }

  /**
   * Larga a conexão atual sem esperar o evento `close`: com o Wi-Fi caído, o fechamento do
   * WebSocket pode levar dezenas de segundos para chegar, e ao vivo isso é tempo demais.
   */
  private abandonSocket(): void {
    const socket = this.socket;
    this.generation += 1;
    this.socket = null;
    this.clearHeartbeat();
    this.rejectPending(new Error('Conexão com o Take interrompida.'));
    if (socket && socket.readyState < 2) socket.close(1000, 'reconnect');
    this.scheduleReconnect();
  }

  private requestStateInternal(): Promise<TakeState> {
    const id = this.id();
    return new Promise<TakeState>((resolve, reject) => {
      const timer = setTimeout(() => {
        this.pending.delete(id);
        reject(new Error('O Take não respondeu ao estado.'));
      }, REQUEST_TIMEOUT_MS);
      this.pending.set(id, { resolve: (value) => resolve(value as TakeState), reject, timer, kind: 'state' });
      this.send({ type: 'state', id });
    });
  }

  private clearHeartbeat(): void {
    if (this.pingInterval !== null) clearInterval(this.pingInterval);
    this.pingInterval = null;
    for (const ping of this.pings.values()) clearTimeout(ping.timer);
    this.pings.clear();
  }

  private scheduleReconnect(delay?: number): void {
    if (this.manualDisconnect || this.backgroundPaused || !this.target || this.reconnectTimer !== null) return;
    const backoff = RECONNECT_DELAYS[Math.min(this.reconnectAttempt, RECONNECT_DELAYS.length - 1)];
    this.reconnectAttempt += 1;
    this.setStatus('reconnecting');
    this.reconnectTimer = setTimeout(() => {
      this.reconnectTimer = null;
      void this.openSocket(true);
    }, delay ?? backoff);
  }

  private cancelReconnect(): void {
    if (this.reconnectTimer !== null) clearTimeout(this.reconnectTimer);
    this.reconnectTimer = null;
  }

  private rejectPending(error: Error): void {
    for (const request of this.pending.values()) {
      clearTimeout(request.timer);
      request.reject(error);
    }
    this.pending.clear();
  }

  private send(message: Record<string, unknown>): void {
    if (!this.socket || this.socket.readyState !== 1) return;
    try {
      this.socket.send(JSON.stringify(message));
    } catch (error) {
      this.emitError('send_failed', error instanceof Error ? error.message : undefined);
    }
  }

  private id(): string {
    this.nextId += 1;
    return String(this.nextId);
  }

  private setStatus(status: ConnectionStatus): void {
    this.status = status;
    this.emit('status', status);
  }

  private emitError(code: string, message?: string): void {
    this.emit('error', { code, ...(message ? { message } : {}) });
  }

  private emit<K extends EventName>(event: K, payload: TakeClientEvents[K]): void {
    for (const listener of this.listeners.get(event) ?? []) listener(payload as never);
  }
}
