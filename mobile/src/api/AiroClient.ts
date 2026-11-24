import { Heartbeat, type HeartbeatTimers } from './Heartbeat';
import { AiroCloseHandler } from './AiroCloseHandler';
import { RequestRegistry } from './RequestRegistry';
import { ReconnectPolicy } from './ReconnectPolicy';
import { AiroSocketTransport } from './AiroSocketTransport';
import { AiroMessageHandler } from './AiroMessageHandler';
import type { SocketCloseEvent, AiroSocket } from './SocketTypes';
import { emptyAiroState } from './reducer';
import type { CallResult, ConnectionStatus, Permission, AiroEvent, AiroState, AiroTarget } from './protocol';

export type { CallResult } from './protocol';
export type { SocketCloseEvent, SocketMessageEvent, AiroSocket } from './SocketTypes';

export interface AiroClientStorage {
  getToken(host: string, port: number): Promise<string | null>;
  saveToken(host: string, port: number, token: string): Promise<void>;
  clearToken(host: string, port: number): Promise<void>;
}

export interface AiroClientOptions {
  createSocket: (url: string) => AiroSocket;
  storage: AiroClientStorage;
  clientName: string;
  now?: () => number;
  heartbeatTimers?: HeartbeatTimers;
}

export interface AiroClientEvents {
  status: ConnectionStatus;
  permissions: Permission[];
  state: AiroState;
  event: AiroEvent;
  latency: number | null;
  serverInfo: { project?: string; host?: string; httpPort?: number | null; wsPort?: number | null };
  error: { code: string; message?: string };
  log: string;
}

type EventName = keyof AiroClientEvents;
type Listener<T> = (payload: T) => void;

export class AiroClient {
  private readonly listeners = new Map<EventName, Set<Listener<never>>>();
  private readonly requests = new RequestRegistry();
  private readonly reconnectPolicy = new ReconnectPolicy();
  private readonly heartbeat: Heartbeat;
  private readonly messages: AiroMessageHandler;
  private readonly closeHandler: AiroCloseHandler;
  private readonly transport: AiroSocketTransport;
  private target: AiroTarget | null = null;
  private token: string | null = null;
  private permissions: Permission[] = [];
  private state: AiroState = emptyAiroState;
  private status: ConnectionStatus = 'disconnected';
  private reconnectTimer: ReturnType<typeof setTimeout> | null = null;
  private manualDisconnect = true;
  private backgroundPaused = false;

  constructor(private readonly options: AiroClientOptions) {
    this.heartbeat = new Heartbeat({ nextId: () => this.requests.nextId(), now: options.now, timers: options.heartbeatTimers });
    this.messages = new AiroMessageHandler({
      requests: this.requests,
      heartbeat: this.heartbeat,
      clientName: options.clientName,
      saveToken: options.storage.saveToken,
      getTarget: () => this.target,
      updateTarget: (details) => {
        if (!this.target) return;
        this.target = {
          ...this.target,
          ...(details.host ? { name: details.host } : {}),
          ...('httpPort' in details ? { httpPort: details.httpPort ?? null } : {}),
          ...(typeof details.wsPort === 'number' ? { port: details.wsPort } : {}),
        };
      },
      setToken: (token) => { this.token = token },
      getStatus: () => this.status,
      setPermissions: (permissions) => { this.permissions = permissions },
      getState: () => this.state,
      setState: (state) => { this.state = state },
      send: (message) => this.send(message),
      requestState: () => this.requestStateInternal(),
      disconnect: () => this.disconnect(),
      abandonSocket: () => this.abandonSocket(),
      onConnected: () => this.onConnected(),
      emit: (event, payload) => this.emit(event as EventName, payload as never),
      emitError: (code, message) => this.emitError(code, message),
    });
    this.closeHandler = new AiroCloseHandler({
      shouldIgnore: () => this.manualDisconnect || this.backgroundPaused,
      getTarget: () => this.target,
      clearToken: (target) => { void this.options.storage.clearToken(target.host, target.port) },
      setToken: (token) => { this.token = token },
      setManualDisconnect: () => { this.manualDisconnect = true },
      setStatus: (status) => this.setStatus(status),
      emitError: (code, message) => this.emitError(code, message),
      emitLog: (message) => this.emit('log', message),
      scheduleReconnect: (longWait) => this.scheduleReconnect(longWait),
    });
    this.transport = new AiroSocketTransport(options.createSocket, {
      open: () => this.onOpen(),
      message: (raw) => this.messages.handle(raw),
      close: (event) => this.handleClose(event),
      error: () => this.emitError('network_error'),
    });
  }

  on<K extends EventName>(event: K, listener: Listener<AiroClientEvents[K]>): () => void {
    let listeners = this.listeners.get(event);
    if (!listeners) this.listeners.set(event, listeners = new Set());
    listeners.add(listener as Listener<never>);
    return () => listeners?.delete(listener as Listener<never>);
  }

  getStatus(): ConnectionStatus { return this.status }
  getPermissions(): Permission[] { return [...this.permissions] }
  getCurrentState(): AiroState { return this.state }

  async connect(target: AiroTarget): Promise<void> {
    this.cancelReconnect();
    this.manualDisconnect = false;
    this.backgroundPaused = false;
    this.reconnectPolicy.reset();
    this.target = target;
    this.token = target.token ?? (target.pairingCode ? null : await this.options.storage.getToken(target.host, target.port));
    await this.openSocket(false);
  }

  disconnect(): void {
    this.manualDisconnect = true;
    this.backgroundPaused = false;
    this.cancelReconnect();
    this.heartbeat.stop();
    this.requests.rejectAll(new Error('Conexão encerrada.'));
    this.setStatus('disconnected');
    this.closeCurrentSocket(4000, 'operator disconnect');
  }

  pauseForBackground(): void {
    if (!this.target || this.status === 'disconnected' || this.backgroundPaused) return;
    this.backgroundPaused = true;
    this.cancelReconnect();
    this.heartbeat.stop();
    this.requests.rejectAll(new Error('App em segundo plano.'));
    this.setStatus('disconnected');
    this.closeCurrentSocket(4000, 'app background');
  }

  async resumeFromBackground(): Promise<void> {
    if (!this.backgroundPaused || !this.target) return;
    this.backgroundPaused = false;
    await this.openSocket(true);
  }

  call(name: string, params?: Record<string, string | number | boolean>): Promise<CallResult> {
    if (this.status !== 'connected') return Promise.reject(new Error('O Airo está desconectado.'));
    return this.requests.request('function', (id) => this.send({ type: 'function', id, name, ...(params ? { params } : {}) }));
  }

  requestState(): Promise<AiroState> {
    if (this.status !== 'connected') return Promise.reject(new Error('O Airo está desconectado.'));
    return this.requestStateInternal();
  }

  private async openSocket(reconnecting: boolean): Promise<void> {
    if (!this.target || this.manualDisconnect || this.backgroundPaused) return;
    this.heartbeat.stop();
    this.setStatus(reconnecting ? 'reconnecting' : this.target.pairingCode && !this.token ? 'pairing' : 'connecting');
    const host = this.target.host.includes(':') && !this.target.host.startsWith('[') ? `[${this.target.host}]` : this.target.host;
    try {
      this.transport.open(`ws://${host}:${this.target.port}`);
    } catch (error) {
      this.emitError('connection_failed', error instanceof Error ? error.message : undefined);
      this.scheduleReconnect();
    }
  }

  private onOpen(): void {
    if (this.token) return this.send({ type: 'hello', token: this.token, client: this.options.clientName });
    if (this.target?.pairingCode) {
      const id = this.requests.nextId();
      this.messages.setPairingId(id);
      this.setStatus('pairing');
      this.send({ type: 'pair', id, code: this.target.pairingCode.replace(/\s/g, ''), client: this.options.clientName });
      return;
    }
    this.emitError('missing_token');
    this.disconnect();
  }

  private onConnected(): void {
    this.reconnectPolicy.reset();
    this.setStatus('connected');
    this.startHeartbeat();
  }

  private handleClose(event: SocketCloseEvent): void {
    this.heartbeat.stop();
    this.requests.rejectAll(new Error('Conexão com o Airo interrompida.'));
    this.closeHandler.handle(event);
  }

  private startHeartbeat(): void {
    this.heartbeat.start(
      (id) => this.send({ type: 'ping', id }),
      (latency) => this.emit('latency', latency),
      () => { this.emitError('ping_timeout'); this.abandonSocket(); },
    );
  }

  private abandonSocket(): void {
    const socket = this.transport.detachForReconnect();
    this.heartbeat.stop();
    this.requests.rejectAll(new Error('Conexão com o Airo interrompida.'));
    if (socket && socket.readyState < 2) socket.close(1000, 'reconnect');
    this.scheduleReconnect();
  }

  private requestStateInternal(): Promise<AiroState> {
    return this.requests.request('state', (id) => this.send({ type: 'state', id }));
  }

  private scheduleReconnect(longWait = false): void {
    if (this.manualDisconnect || this.backgroundPaused || !this.target || this.reconnectTimer !== null) return;
    this.setStatus('reconnecting');
    this.reconnectTimer = setTimeout(() => {
      this.reconnectTimer = null;
      void this.openSocket(true);
    }, this.reconnectPolicy.nextDelay(longWait));
  }

  private cancelReconnect(): void {
    if (this.reconnectTimer !== null) clearTimeout(this.reconnectTimer);
    this.reconnectTimer = null;
  }

  private closeCurrentSocket(code: number, reason: string): void {
    this.transport.closeCurrent(code, reason);
  }

  private send(message: Record<string, unknown>): void {
    try { this.transport.send(JSON.stringify(message)) } catch (error) {
      this.emitError('send_failed', error instanceof Error ? error.message : undefined);
    }
  }

  private setStatus(status: ConnectionStatus): void {
    this.status = status;
    this.emit('status', status);
  }

  private emitError(code: string, message?: string): void {
    this.emit('error', { code, ...(message ? { message } : {}) });
  }

  private emit<K extends EventName>(event: K, payload: AiroClientEvents[K]): void {
    for (const listener of this.listeners.get(event) ?? []) listener(payload as never);
  }
}
