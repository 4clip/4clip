import type { CallResult, FourclipState } from './protocol';

export type RequestKind = 'function' | 'state';

interface PendingRequest {
  kind: RequestKind;
  resolve: (value: unknown) => void;
  reject: (error: Error) => void;
  timer: ReturnType<typeof setTimeout>;
}

export interface RequestRegistryTimers {
  setTimeout: typeof setTimeout;
  clearTimeout: typeof clearTimeout;
}

const DEFAULT_TIMEOUT_MS = 10_000;

export class RequestRegistry {
  private readonly pending = new Map<string, PendingRequest>();
  private sequence = 0;

  constructor(
    private readonly timers: RequestRegistryTimers = { setTimeout, clearTimeout },
    private readonly timeoutMs = DEFAULT_TIMEOUT_MS,
  ) {}

  nextId(): string {
    this.sequence += 1;
    return String(this.sequence);
  }

  request<T>(kind: RequestKind, send: (id: string) => void): Promise<T> {
    const id = this.nextId();
    return new Promise<T>((resolve, reject) => {
      const timer = this.timers.setTimeout(() => {
        this.pending.delete(id);
        reject(new Error(kind === 'state' ? 'O 4clip não respondeu ao estado.' : 'O 4clip não respondeu a tempo.'));
      }, this.timeoutMs);
      this.pending.set(id, { kind, resolve: (value) => resolve(value as T), reject, timer });
      send(id);
    });
  }

  resolveResult(id: string, result: CallResult): boolean {
    return this.resolve(id, 'function', result);
  }

  resolveState(id: string, state: FourclipState): boolean {
    return this.resolve(id, 'state', state);
  }

  rejectAll(error: Error): void {
    for (const request of this.pending.values()) {
      this.timers.clearTimeout(request.timer);
      request.reject(error);
    }
    this.pending.clear();
  }

  private resolve(id: string, kind: RequestKind, value: unknown): boolean {
    const request = this.pending.get(id);
    if (!request || request.kind !== kind) return false;
    this.timers.clearTimeout(request.timer);
    this.pending.delete(id);
    request.resolve(value);
    return true;
  }
}
