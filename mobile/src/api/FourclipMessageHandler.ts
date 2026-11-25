import { Heartbeat } from './Heartbeat';
import { RequestRegistry } from './RequestRegistry';
import type { FourclipClientEvents } from './FourclipClient';
import type { CallResult, ConnectionStatus, Permission, FourclipEvent, FourclipServerMessage, FourclipState, FourclipTarget } from './protocol';
import { reduceFourclipState } from './reducer';

interface FourclipMessageHandlerOptions {
  requests: RequestRegistry;
  heartbeat: Heartbeat;
  clientName: string;
  saveToken: (host: string, port: number, token: string) => Promise<void>;
  getTarget: () => FourclipTarget | null;
  updateTarget: (details: { host?: string; httpPort?: number | null; wsPort?: number | null }) => void;
  setToken: (token: string) => void;
  getStatus: () => ConnectionStatus;
  setPermissions: (permissions: Permission[]) => void;
  getState: () => FourclipState;
  setState: (state: FourclipState) => void;
  send: (message: Record<string, unknown>) => void;
  requestState: () => Promise<FourclipState>;
  disconnect: () => void;
  abandonSocket: () => void;
  onConnected: () => void;
  emit: (event: keyof FourclipClientEvents, payload: unknown) => void;
  emitError: (code: string, message?: string) => void;
}

export class FourclipMessageHandler {
  private pairingId: string | null = null;

  constructor(private readonly options: FourclipMessageHandlerOptions) {}

  setPairingId(id: string): void { this.pairingId = id }

  handle(raw: unknown): void {
    let message: FourclipServerMessage;
    try {
      message = JSON.parse(typeof raw === 'string' ? raw : String(raw)) as FourclipServerMessage;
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

  private handleHello(message: Extract<FourclipServerMessage, { type: 'hello' }>): void {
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

  private handleResult(message: Extract<FourclipServerMessage, { type: 'result' }>): void {
    const result = Object.fromEntries(Object.entries(message).filter(([key]) => key !== 'type' && key !== 'id')) as CallResult;
    this.options.requests.resolveResult(String(message.id), result);
  }

  private handleState(message: Extract<FourclipServerMessage, { type: 'state' }>): void {
    this.updateServerInfo(message.state);
    const state = reduceFourclipState(this.options.getState(), message);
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

  private handleEvent(message: FourclipEvent): void {
    const state = reduceFourclipState(this.options.getState(), message);
    this.options.setState(state);
    this.emit('event', message);
    this.emit('state', state);
  }

  private handleError(code: string, message?: string): void {
    this.options.emitError(code, message);
    const pairingErrors = ['invalid_code', 'code_expired', 'too_many_attempts', 'pairing_failed'];
    if (this.options.getStatus() === 'pairing' && pairingErrors.includes(code)) this.options.disconnect();
  }

  private emit<K extends keyof FourclipClientEvents>(event: K, payload: FourclipClientEvents[K]): void {
    this.options.emit(event, payload);
  }
}
