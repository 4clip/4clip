import type { SocketCloseEvent, FourclipSocket } from './SocketTypes';

export interface FourclipSocketTransportHandlers {
  open: () => void;
  message: (data: unknown) => void;
  close: (event: SocketCloseEvent) => void;
  error: () => void;
}

export class FourclipSocketTransport {
  private socket: FourclipSocket | null = null;
  private generation = 0;

  constructor(
    private readonly createSocket: (url: string) => FourclipSocket,
    private readonly handlers: FourclipSocketTransportHandlers,
  ) {}

  open(url: string): void {
    const generation = ++this.generation;
    const socket = this.createSocket(url);
    this.socket = socket;
    socket.addEventListener('open', () => {
      if (this.isCurrent(socket, generation)) this.handlers.open();
    });
    socket.addEventListener('message', (event) => {
      if (this.isCurrent(socket, generation)) this.handlers.message(event.data);
    });
    socket.addEventListener('close', (event) => {
      if (generation !== this.generation) return;
      this.socket = null;
      this.handlers.close(event);
    });
    socket.addEventListener('error', () => {
      if (this.isCurrent(socket, generation)) this.handlers.error();
    });
  }

  send(data: string): void {
    if (!this.socket || this.socket.readyState !== 1) return;
    this.socket.send(data);
  }

  closeCurrent(code: number, reason: string): void {
    const socket = this.socket;
    this.socket = null;
    if (socket && socket.readyState < 2) socket.close(code, reason);
  }

  detachForReconnect(): FourclipSocket | null {
    const socket = this.socket;
    this.generation += 1;
    this.socket = null;
    return socket;
  }

  private isCurrent(socket: FourclipSocket, generation: number): boolean {
    return generation === this.generation && this.socket === socket;
  }
}
