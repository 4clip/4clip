export interface SocketMessageEvent {
  data: unknown;
}

export interface SocketCloseEvent {
  code: number;
  reason?: string;
}

export interface FourclipSocket {
  readyState: number;
  send(data: string): void;
  close(code?: number, reason?: string): void;
  addEventListener(event: 'open', listener: () => void): void;
  addEventListener(event: 'message', listener: (event: SocketMessageEvent) => void): void;
  addEventListener(event: 'close', listener: (event: SocketCloseEvent) => void): void;
  addEventListener(event: 'error', listener: (event: unknown) => void): void;
}
