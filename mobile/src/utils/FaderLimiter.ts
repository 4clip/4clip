export interface FaderScheduler {
  now(): number;
  setTimeout(callback: () => void, delay: number): ReturnType<typeof setTimeout>;
  clearTimeout(handle: ReturnType<typeof setTimeout>): void;
}

const systemScheduler: FaderScheduler = {
  now: () => Date.now(),
  setTimeout: (callback, delay) => setTimeout(callback, delay),
  clearTimeout: (handle) => clearTimeout(handle),
};

export class FaderLimiter {
  private lastSentAt = Number.NEGATIVE_INFINITY;
  private queuedValue: number | null = null;
  private timer: ReturnType<typeof setTimeout> | null = null;

  constructor(
    private readonly send: (value: number) => void,
    private readonly intervalMs = 67,
    private readonly scheduler: FaderScheduler = systemScheduler,
  ) {}

  change(value: number): void {
    const next = clamp(value);
    const elapsed = this.scheduler.now() - this.lastSentAt;
    if (elapsed >= this.intervalMs) {
      this.flush(next);
      return;
    }

    this.queuedValue = next;
    if (this.timer === null) {
      this.timer = this.scheduler.setTimeout(() => {
        this.timer = null;
        if (this.queuedValue !== null) this.flush(this.queuedValue);
      }, this.intervalMs - elapsed);
    }
  }

  finish(value: number): void {
    const next = clamp(value);
    this.cancelTimer();
    this.queuedValue = null;
    this.flush(next);
  }

  dispose(): void {
    this.cancelTimer();
    this.queuedValue = null;
  }

  private flush(value: number): void {
    this.lastSentAt = this.scheduler.now();
    this.queuedValue = null;
    this.send(value);
  }

  private cancelTimer(): void {
    if (this.timer !== null) this.scheduler.clearTimeout(this.timer);
    this.timer = null;
  }
}

function clamp(value: number): number {
  return Math.min(100, Math.max(0, Math.round(value)));
}
