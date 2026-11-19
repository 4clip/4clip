import type { SnapshotConnection, SnapshotSource, SnapshotTarget } from './SnapshotSource';

export interface SnapshotResponse {
  status: number;
  headers: { get(name: string): string | null };
  blob(): Promise<Blob>;
}

export type SnapshotFetch = (url: string, init: { headers: Record<string, string> }) => Promise<SnapshotResponse>;

export interface SnapshotTimers {
  setInterval: typeof setInterval;
  clearInterval: typeof clearInterval;
}

export function buildSnapshotUrl(host: string, httpPort: number, target: SnapshotTarget, width = 640): string {
  const safeHost = host.includes(':') && !host.startsWith('[') ? `[${host}]` : host;
  const targetQuery = typeof target === 'string' ? `target=${target}` : `input=id:${target.inputId}`;
  const safeWidth = Math.min(640, Math.max(1, Math.round(width)));
  return `http://${safeHost}:${httpPort}/api/v1/snapshot?${targetQuery}&w=${safeWidth}`;
}

export class HttpSnapshotSource implements SnapshotSource {
  private connection: SnapshotConnection | null = null;
  private connectionKey: string | null = null;
  private attempted = false;
  private enabled = false;
  private readonly fetcher: SnapshotFetch;
  private readonly timers: SnapshotTimers;
  private readonly activePolls = new Set<() => void>();

  constructor(options: { fetcher?: SnapshotFetch; timers?: SnapshotTimers } = {}) {
    this.fetcher = options.fetcher ?? ((url, init) => fetch(url, init) as Promise<SnapshotResponse>);
    this.timers = options.timers ?? { setInterval, clearInterval };
  }

  async connect(connection: SnapshotConnection): Promise<boolean> {
    const key = `${connection.host}:${connection.httpPort}:${connection.token}`;
    if (this.connectionKey !== key) this.resetForConnection(connection, key);
    if (this.attempted) return this.enabled;
    this.attempted = true;
    try {
      const response = await this.fetchSnapshot('program', 16);
      this.enabled = response?.status === 200 && this.isJpeg(response.headers.get('content-type'));
    } catch {
      this.enabled = false;
    }
    return this.enabled;
  }

  async getSnapshot(target: SnapshotTarget): Promise<string | null> {
    if (!this.enabled || !this.connection) return null;
    try {
      const response = await this.fetchSnapshot(target, typeof target === 'string' ? 640 : 320);
      if (!response || response.status !== 200 || !this.isJpeg(response.headers.get('content-type'))) return null;
      return await this.readAsDataUri(await response.blob());
    } catch {
      return null;
    }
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
    };
    this.activePolls.add(stop);
    return stop;
  }

  stopPolling(): void {
    for (const stop of [...this.activePolls]) stop();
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
  }

  private fetchSnapshot(target: SnapshotTarget, width: number): Promise<SnapshotResponse> {
    if (!this.connection) return Promise.reject(new Error('Prévia sem conexão.'));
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
