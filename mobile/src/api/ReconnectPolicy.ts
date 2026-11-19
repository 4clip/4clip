export interface ReconnectPolicyOptions {
  delays?: number[];
  longDelayMs?: number;
}

export class ReconnectPolicy {
  private attempt = 0;
  private readonly delays: number[];
  private readonly longDelayMs: number;

  constructor(options: ReconnectPolicyOptions = {}) {
    this.delays = options.delays ?? [500, 1_000, 2_000, 5_000];
    this.longDelayMs = options.longDelayMs ?? 5_000;
  }

  nextDelay(longWait = false): number {
    const delay = this.delays[Math.min(this.attempt, this.delays.length - 1)] ?? this.longDelayMs;
    this.attempt += 1;
    return longWait ? this.longDelayMs : delay;
  }

  reset(): void {
    this.attempt = 0;
  }
}
