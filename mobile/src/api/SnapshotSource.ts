export type SnapshotTarget = 'program' | 'preview' | { inputId: number };

export interface SnapshotConnection {
  host: string;
  httpPort: number | null;
  token: string;
}

export interface SnapshotSource {
  connect(connection: SnapshotConnection): Promise<boolean>;
  getSnapshot(target: SnapshotTarget): Promise<string | null>;
  startPolling(target: SnapshotTarget, onSnapshot: (uri: string | null) => void, intervalMs: number): () => void;
  stopPolling(): void;
  disconnect(): void;
}
