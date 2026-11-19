import { Heartbeat } from './Heartbeat';
import { RequestRegistry } from './RequestRegistry';
import type { TakeClientEvents } from './TakeClient';
import type { CallResult, ConnectionStatus, Permission, TakeEvent, TakeServerMessage, TakeState, TakeTarget } from './protocol';
import { reduceTakeState } from './reducer';

interface TakeMessageHandlerOptions {
  requests: RequestRegistry;
  heartbeat: Heartbeat;
  clientName: string;
  saveToken: (host: string, port: number, token: string) => Promise<void>;
  getTarget: () => TakeTarget | null;
  updateTarget: (details: { host?: string; httpPort?: number | null; wsPort?: number | null }) => void;
  setToken: (token: string) => void;
  getStatus: () => ConnectionStatus;
  setPermissions: (permissions: Permission[]) => void;
  getState: () => TakeState;
  setState: (state: TakeState) => void;
  send: (message: Record<string, unknown>) => void;
  requestState: () => Promise<TakeState>;
  disconnect: () => void;
  abandonSocket: () => void;
  onConnected: () => void;
  emit: (event: keyof TakeClientEvents, payload: unknown) => void;
  emitError: (code: string, message?: string) => void;
}

export class TakeMessageHandler {
  private pairingId: string | null = null;

  constructor(private readonly options: TakeMessageHandlerOptions) {}

  setPairingId(id: string): void { this.pairingId = id }

  handle(raw: unknown): void {
    let message: TakeServerMessage;
    try {
      message = JSON.parse(typeof raw === 'string' ? raw : String(raw)) as TakeServerMessage;
    } catch {
      this.options.emit('log', 'Mensagem WebSocket inválida recebida.');
      return;
    }
    switch (message.type) {
      case 'paired': return this.handlePaired(message.id, message.token);
      case 'hello': return this.handleHello(message);
      case 'result': return this.handleResult(message);
      case 'state': return this.handleState(message);
      case 'event': return this.handleEvent(message);
      case 'pong': this.options.heartbeat.receivePong(String(message.id)); return;
      case 'error': return this.handleError(message.code, message.error);
    }
  }

  private handlePaired(id: string, token: string): void {
    const target = this.options.getTarget();
    if (id !== this.pairingId || !target) return;
    this.options.setToken(token);
    void this.options.saveToken(target.host, target.port, token).then(() => {
      this.options.send({ type: 'hello', token, client: this.options.clientName });
    }).catch((error: unknown) => {
      this.options.emitError('token_save_failed', error instanceof Error ? error.message : undefined);
      this.options.disconnect();
    });
  }

  private handleHello(message: Extract<TakeServerMessage, { type: 'hello' }>): void {
    if (!message.ok) {
      this.options.emitError('hello_failed', message.error);
      this.options.disconnect();
      return;
    }
    this.options.setPermissions(message.permissions ?? []);
    this.emit('permissions', [...(message.permissions ?? [])]);
    this.updateServerInfo(message);
    void this.options.requestState().catch((error: unknown) => {
      this.emit('log', String(error));
      this.options.abandonSocket();
    });
  }

  private handleResult(message: Extract<TakeServerMessage, { type: 'result' }>): void {
    const result = Object.fromEntries(Object.entries(message).filter(([key]) => key !== 'type' && key !== 'id')) as CallResult;
    this.options.requests.resolveResult(String(message.id), result);
  }

  private handleState(message: Extract<TakeServerMessage, { type: 'state' }>): void {
    this.updateServerInfo(message.state);
    const state = reduceTakeState(this.options.getState(), message);
    this.options.setState(state);
    this.emit('state', state);
    if (message.id) this.options.requests.resolveState(String(message.id), state);
    if (['connecting', 'pairing', 'reconnecting'].includes(this.options.getStatus())) this.options.onConnected();
  }

  private updateServerInfo(value: { project?: unknown; host?: unknown; httpPort?: unknown; wsPort?: unknown }): void {
    const info = {
      ...(typeof value.project === 'string' ? { project: value.project } : {}),
      ...(typeof value.host === 'string' ? { host: value.host } : {}),
      ...(typeof value.httpPort === 'number' || value.httpPort === null ? { httpPort: value.httpPort } : {}),
      ...(typeof value.wsPort === 'number' || value.wsPort === null ? { wsPort: value.wsPort } : {}),
    };
    if (!Object.keys(info).length) return;
    const targetDetails = {
      ...(typeof info.host === 'string' ? { host: info.host } : {}),
      ...('httpPort' in info ? { httpPort: info.httpPort } : {}),
      ...('wsPort' in info ? { wsPort: info.wsPort } : {}),
    };
    if (Object.keys(targetDetails).length) this.options.updateTarget(targetDetails);
    const state = this.options.getState();
    const nextState = { ...state, ...info };
    this.options.setState(nextState);
    this.emit('state', nextState);
    this.emit('serverInfo', info);
  }

  private handleEvent(message: TakeEvent): void {
    const state = reduceTakeState(this.options.getState(), message);
    this.options.setState(state);
    this.emit('event', message);
    this.emit('state', state);
  }

  private handleError(code: string, message?: string): void {
    this.options.emitError(code, message);
    const pairingErrors = ['invalid_code', 'code_expired', 'too_many_attempts', 'pairing_failed'];
    if (this.options.getStatus() === 'pairing' && pairingErrors.includes(code)) this.options.disconnect();
  }

  private emit<K extends keyof TakeClientEvents>(event: K, payload: TakeClientEvents[K]): void {
    this.options.emit(event, payload);
  }
}
