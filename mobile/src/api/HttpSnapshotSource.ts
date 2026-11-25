import type { SnapshotConnection, SnapshotSource, SnapshotTarget } from './SnapshotSource';

export interface SnapshotResponse {
  status: number;
  headers: { get(name: string): string | null };
  blob(): Promise<Blob>;
  json?(): Promise<unknown>;
}

export type SnapshotFetch = (url: string, init: { headers: Record<string, string> }) => Promise<SnapshotResponse>;

export interface SnapshotTimers {
  setInterval: typeof setInterval;
  clearInterval: typeof clearInterval;
}

const WIDTH_STEPS = [160, 320, 480, 640];

function normalizeWidth(width: number): number {
  return WIDTH_STEPS.find((step) => step >= Math.max(1, Math.round(width))) ?? 640;
}

function snapshotKey(target: SnapshotTarget): string {
  return typeof target === 'string' ? target : `input:${target.inputId}`;
}

export function buildSnapshotUrl(host: string, httpPort: number | null, target: SnapshotTarget, width = 640): string {
  if (httpPort === null) throw new Error('A API HTTP do 4clip está desligada.');
  const safeHost = host.includes(':') && !host.startsWith('[') ? `[${host}]` : host;
  const targetQuery = typeof target === 'string' ? `target=${target}` : `input=id:${target.inputId}`;
  return `http://${safeHost}:${httpPort}/api/v1/snapshot?${targetQuery}&w=${normalizeWidth(width)}`;
}

export class HttpSnapshotSource implements SnapshotSource {
  private connection: SnapshotConnection | null = null;
  private connectionKey: string | null = null;
  private attempted = false;
  private enabled = false;
  private readonly fetcher: SnapshotFetch;
  private readonly timers: SnapshotTimers;
  private readonly now: () => number;
  private readonly activePolls = new Set<() => void>();
  private readonly pollCallbacks = new Map<() => void, (uri: string | null) => void>();
  private readonly blockedTargets = new Set<string>();
  private readonly retryAfter = new Map<string, number>();
  private loggedUnauthorized = false;

  constructor(options: { fetcher?: SnapshotFetch; timers?: SnapshotTimers; now?: () => number } = {}) {
    this.fetcher = options.fetcher ?? ((url, init) => fetch(url, init) as Promise<SnapshotResponse>);
    this.timers = options.timers ?? { setInterval, clearInterval };
    this.now = options.now ?? Date.now;
  }

  async connect(connection: SnapshotConnection): Promise<boolean> {
    const key = `${connection.host}:${connection.httpPort}:${connection.token}`;
    if (this.connectionKey !== key) this.resetForConnection(connection, key);
    if (this.attempted) return this.enabled;
    this.attempted = true;
    if (connection.httpPort === null) return false;
    try {
      const response = await this.fetchSnapshot('program', 160);
      this.enabled = this.isJpeg(response.headers.get('content-type')) && response.status === 200;
      if (response.status === 503) {
        this.enabled = await this.recordRetry('program', response);
      } else if (response.status === 401 || response.status === 403) {
        this.disableForAuthorization(response.status);
      }
    } catch {
      this.enabled = false;
    }
    return this.enabled;
  }

  async getSnapshot(target: SnapshotTarget): Promise<string | null> {
    const key = snapshotKey(target);
    if (!this.enabled || !this.connection || this.blockedTargets.has(key)) return null;
    if ((this.retryAfter.get(key) ?? 0) > this.now()) return null;
    try {
      const response = await this.fetchSnapshot(target, typeof target === 'string' ? 480 : 320);
      if (response.status === 200 && this.isJpeg(response.headers.get('content-type'))) {
        this.retryAfter.delete(key);
        return await this.readAsDataUri(await response.blob());
      }
      await this.handleUnavailable(key, response);
    } catch {
      // Network errors leave the colored preview in place. Polling retries on its next tick.
    }
    return null;
  }

  startPolling(target: SnapshotTarget, onSnapshot: (uri: string | null) => void, intervalMs: number): () => void {
    if (!this.enabled) return () => undefined;
    let active = true;
    let loading = false;
    const poll = async () => {
      if (!active || loading) return;
      loading = true;
      const uri = await this.getSnapshot(target);
      loading = false;
      if (active) onSnapshot(uri);
    };
    void poll();
    const timer = this.timers.setInterval(() => { void poll() }, intervalMs);
    const stop = () => {
      if (!active) return;
      active = false;
      this.timers.clearInterval(timer);
      this.activePolls.delete(stop);
      this.pollCallbacks.delete(stop);
    };
    this.activePolls.add(stop);
    this.pollCallbacks.set(stop, onSnapshot);
    return stop;
  }

  stopPolling(clearSnapshots = false): void {
    for (const stop of [...this.activePolls]) {
      if (clearSnapshots) this.pollCallbacks.get(stop)?.(null);
      stop();
    }
  }

  disconnect(): void {
    this.stopPolling();
    this.connection = null;
    this.connectionKey = null;
    this.attempted = false;
    this.enabled = false;
  }

  private resetForConnection(connection: SnapshotConnection, key: string): void {
    this.stopPolling();
    this.connection = connection;
    this.connectionKey = key;
    this.attempted = false;
    this.enabled = false;
    this.blockedTargets.clear();
    this.retryAfter.clear();
    this.loggedUnauthorized = false;
  }

  private async handleUnavailable(key: string, response: SnapshotResponse): Promise<void> {
    if (response.status === 404) {
      this.blockedTargets.add(key);
    } else if (response.status === 503) {
      await this.recordRetry(key, response);
    } else if (response.status === 401 || response.status === 403) {
      this.disableForAuthorization(response.status);
    }
  }

  private async recordRetry(key: string, response: SnapshotResponse): Promise<boolean> {
    const seconds = Number(response.headers.get('retry-after'));
    const body = await response.json?.().catch(() => null);
    const code = body && typeof body === 'object' && 'code' in body ? body.code : undefined;
    if (code === 'not_available') {
      this.enabled = false;
      this.stopPolling(true);
      return false;
    }
    if (Number.isFinite(seconds) && seconds > 0) this.retryAfter.set(key, this.now() + seconds * 1000);
    return this.enabled || seconds === 1;
  }

  private disableForAuthorization(status: number): void {
    this.enabled = false;
    this.stopPolling(true);
    if (this.loggedUnauthorized) return;
    this.loggedUnauthorized = true;
    console.warn(`Prévia do 4clip desligada: HTTP ${status} ao consultar snapshots.`);
  }

  private fetchSnapshot(target: SnapshotTarget, width: number): Promise<SnapshotResponse> {
    if (!this.connection || this.connection.httpPort === null) return Promise.reject(new Error('Prévia sem conexão HTTP.'));
    return this.fetcher(buildSnapshotUrl(this.connection.host, this.connection.httpPort, target, width), {
      headers: { Authorization: `Bearer ${this.connection.token}` },
    });
  }

  private isJpeg(contentType: string | null): boolean {
    return contentType?.split(';')[0]?.trim().toLowerCase() === 'image/jpeg';
  }

  private readAsDataUri(blob: Blob): Promise<string> {
    return new Promise((resolve, reject) => {
      const reader = new FileReader();
      reader.onload = () => typeof reader.result === 'string' ? resolve(reader.result) : reject(new Error('JPEG inválido.'));
      reader.onerror = () => reject(new Error('JPEG inválido.'));
      reader.readAsDataURL(blob);
    });
  }
}
