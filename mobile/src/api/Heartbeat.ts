export interface HeartbeatTimers {
  setInterval: (handler: () => void, timeout: number) => ReturnType<typeof setInterval>;
  clearInterval: (timer: ReturnType<typeof setInterval>) => void;
  setTimeout: (handler: () => void, timeout: number) => ReturnType<typeof setTimeout>;
  clearTimeout: (timer: ReturnType<typeof setTimeout>) => void;
}

export interface HeartbeatOptions {
  nextId: () => string;
  now?: () => number;
  timers?: HeartbeatTimers;
  intervalMs?: number;
  timeoutMs?: number;
}

interface PendingPing {
  sentAt: number;
  timer: ReturnType<typeof setTimeout>;
}

function setIntervalTimer(handler: () => void, timeout: number): ReturnType<typeof setInterval> {
  return globalThis.setInterval(handler, timeout);
}

function setTimeoutTimer(handler: () => void, timeout: number): ReturnType<typeof setTimeout> {
  return globalThis.setTimeout(handler, timeout);
}

const defaultTimers: HeartbeatTimers = {
  setInterval: setIntervalTimer,
  clearInterval: (timer) => globalThis.clearInterval(timer),
  setTimeout: setTimeoutTimer,
  clearTimeout: (timer) => globalThis.clearTimeout(timer),
};

export class Heartbeat {
  private readonly pings = new Map<string, PendingPing>();
  private interval: ReturnType<typeof setInterval> | null = null;
  private readonly now: () => number;
  private readonly timers: HeartbeatTimers;
  private readonly intervalMs: number;
  private readonly timeoutMs: number;

  constructor(private readonly options: HeartbeatOptions) {
    this.now = options.now ?? Date.now;
    this.timers = options.timers ?? defaultTimers;
    this.intervalMs = options.intervalMs ?? 5_000;
    this.timeoutMs = options.timeoutMs ?? 10_000;
  }

  start(send: (id: string) => void, onLatency: (ms: number) => void, onTimeout: () => void): void {
    this.stop();
    this.interval = this.timers.setInterval(() => this.ping(send, onTimeout), this.intervalMs);
    this.onLatency = onLatency;
  }

  private onLatency: (ms: number) => void = () => undefined;

  receivePong(id: string): boolean {
    const ping = this.pings.get(id);
    if (!ping) return false;
    this.timers.clearTimeout(ping.timer);
    this.pings.delete(id);
    this.onLatency(Math.max(0, this.now() - ping.sentAt));
    return true;
  }

  stop(): void {
    if (this.interval !== null) this.timers.clearInterval(this.interval);
    this.interval = null;
    for (const ping of this.pings.values()) this.timers.clearTimeout(ping.timer);
    this.pings.clear();
  }

  private ping(send: (id: string) => void, onTimeout: () => void): void {
    const id = this.options.nextId();
    const timer = this.timers.setTimeout(() => {
      this.pings.delete(id);
      onTimeout();
    }, this.timeoutMs);
    this.pings.set(id, { sentAt: this.now(), timer });
    send(id);
  }
}
