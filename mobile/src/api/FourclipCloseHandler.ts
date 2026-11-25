import { actionForCloseCode } from './closeCodes';
import type { SocketCloseEvent } from './SocketTypes';
import type { ConnectionStatus, FourclipTarget } from './protocol';

interface FourclipCloseHandlerOptions {
  shouldIgnore: () => boolean;
  getTarget: () => FourclipTarget | null;
  clearToken: (target: FourclipTarget) => void;
  setToken: (token: null) => void;
  setManualDisconnect: () => void;
  setStatus: (status: ConnectionStatus) => void;
  emitError: (code: string, message?: string) => void;
  emitLog: (message: string) => void;
  scheduleReconnect: (longWait?: boolean) => void;
}

export class FourclipCloseHandler {
  constructor(private readonly options: FourclipCloseHandlerOptions) {}

  handle(event: SocketCloseEvent): void {
    if (this.options.shouldIgnore()) return;
    const action = actionForCloseCode(event.code);
    if (action === 'operator-disconnected') return this.disconnect('operator_disconnected', event.reason);
    if (action === 'clear-token') return this.clearToken(event.reason);
    if (action === 'protocol-error') return this.protocolError(event.reason);
    if (action === 'retry-slowly') this.options.emitError('client_limit', event.reason);
    this.options.scheduleReconnect(action === 'retry-slowly');
  }

  private clearToken(reason?: string): void {
    const target = this.options.getTarget();
    if (target) this.options.clearToken(target);
    this.options.setToken(null);
    this.disconnect('token_invalid', reason);
  }

  private protocolError(reason?: string): void {
    this.options.emitLog('O 4clip encerrou a conexão com o código 1009; verifique o protocolo da mensagem.');
    this.disconnect('protocol_bug', reason);
  }

  private disconnect(code: string, reason?: string): void {
    this.options.emitError(code, reason);
    this.options.setManualDisconnect();
    this.options.setStatus('disconnected');
  }
}
