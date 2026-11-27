export type Permission = 'read' | 'inputs' | 'broadcast' | 'audio';

export const DEFAULT_HTTP_PORT = 4601;

export type InputKind =
  | 'camera'
  | 'screen'
  | 'network'
  | 'stream'
  | 'video'
  | 'image'
  | 'list'
  | 'slides'
  | 'title'
  | 'browser'
  | 'plugin';

export type Tally = 'program' | 'preview' | 'off';

export interface FourclipInput {
  id: number;
  number: number;
  name: string;
  kind: InputKind;
  state: Tally;
}

export interface AudioChannel {
  number: number;
  name: string;
  master: boolean;
  volume: number;
  volumeDb: number;
  muted: boolean;
  buses: string[];
}

export interface AudioBus {
  bus: string;
  name: string;
  active: boolean;
}

export interface FourclipAudio {
  channels: AudioChannel[];
  buses: AudioBus[];
}

export interface Transition {
  number: number;
  name: string;
  kind: 'Cut' | 'Fade' | 'Merge' | 'Wipe' | 'Stinger' | string;
  durationMs: number;
}

/** Canais de overlay do 4clip (OV1–OV3; versões até a 0.2.3 mandavam 4). */
export const OVERLAY_CHANNEL_COUNT = 3;

export interface FourclipState {
  program: FourclipInput | null;
  preview: FourclipInput | null;
  /** Um por canal (OVERLAY_CHANNEL_COUNT); `null` quando o canal está vazio. */
  overlays: (FourclipInput | null)[];
  ftb: boolean;
  recording: boolean;
  streaming: boolean;
  multiCorder: boolean;
  replay: boolean;
  inputs: FourclipInput[];
  audio: FourclipAudio;
  transitions: Transition[];
  hymn: HymnChanged | null;
  hymnal: HymnalState | null;
  project?: string;
  host?: string;
  httpPort?: number | null;
  wsPort?: number | null;
}

export interface HymnQueueItem {
  hymnal: string | null;
  number: number | null;
  title: string | null;
  current: boolean;
}

export interface HymnalState {
  presentation: string;
  input: number | null;
  hymnal: string | null;
  number: number | null;
  title: string | null;
  stanza: number;
  stanzas: number;
  chorus: boolean;
  end: boolean;
  text: string;
  lines: string;
  hidden: boolean;
  queue: HymnQueueItem[];
}

export interface HymnChanged {
  presentation: string;
  hymnal: string;
  number: number;
  title: string;
  stanza: number;
  stanzas: number;
  chorus: boolean;
  text: string;
  lines: string;
}

export interface FourclipHello {
  type: 'hello';
  token: string;
  client: string;
}

export interface FourclipPair {
  type: 'pair';
  id: string;
  code: string;
  client: string;
}

export interface FourclipFunction {
  type: 'function';
  id: string;
  name: string;
  params?: Record<string, string | number | boolean>;
}

export interface FourclipEvent {
  type: 'event';
  event: string;
  data: Record<string, unknown>;
}

export interface FourclipResult {
  type: 'result';
  id: string;
  ok: boolean;
  code?: string;
  error?: string;
  [field: string]: unknown;
}

export interface CallResult {
  ok: boolean;
  code?: string;
  error?: string;
  results?: HymnSearchResult[];
  [field: string]: unknown;
}

export interface HymnSearchResult {
  hymnal: string;
  number: number;
  title: string;
}

export interface FourclipStateResponse {
  type: 'state';
  id?: string;
  state: Omit<FourclipState, 'hymn'>;
}

export interface FourclipError {
  type: 'error';
  id?: string;
  code: string;
  error?: string;
}

export interface FourclipHelloResponse {
  type: 'hello';
  ok: boolean;
  server?: string;
  protocol?: number;
  permissions?: Permission[];
  project?: string;
  host?: string;
  httpPort?: number | null;
  wsPort?: number | null;
  code?: string;
  error?: string;
}

export interface FourclipPong {
  type: 'pong';
  id: string;
}

export type FourclipServerMessage =
  | FourclipHelloResponse
  | ({ type: 'paired'; id: string; token: string; permissions: Permission[] })
  | FourclipResult
  | FourclipStateResponse
  | FourclipEvent
  | FourclipError
  | FourclipPong;

export type ConnectionStatus =
  | 'disconnected'
  | 'connecting'
  | 'pairing'
  | 'connected'
  | 'reconnecting';

export interface FourclipTarget {
  host: string;
  port: number;
  httpPort: number | null;
  name?: string;
  token?: string;
  pairingCode?: string;
}

export function inputRef(input: Pick<FourclipInput, 'id'>): string {
  return `id:${input.id}`;
}
