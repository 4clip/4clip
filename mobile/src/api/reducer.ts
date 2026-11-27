import type {
  AudioBus,
  AudioChannel,
  HymnChanged,
  HymnalState,
  FourclipAudio,
  FourclipInput,
  FourclipState,
  Transition,
} from './protocol';
import { OVERLAY_CHANNEL_COUNT } from './protocol';

export const emptyFourclipState: FourclipState = {
  program: null,
  preview: null,
  overlays: Array(OVERLAY_CHANNEL_COUNT).fill(null),
  ftb: false,
  recording: false,
  streaming: false,
  multiCorder: false,
  replay: false,
  inputs: [],
  audio: { channels: [], buses: [] },
  transitions: [],
  hymn: null,
  hymnal: null,
};

type UnknownRecord = Record<string, unknown>;

function record(value: unknown): UnknownRecord {
  return value !== null && typeof value === 'object' ? (value as UnknownRecord) : {};
}

// Lista mais longa (4clip antigo, com 4 canais) é cortada; mais curta, completada com vazios.
function overlayChannels(value: unknown): FourclipState['overlays'] {
  const overlays = Array.isArray(value) ? value.slice(0, OVERLAY_CHANNEL_COUNT) : [];
  while (overlays.length < OVERLAY_CHANNEL_COUNT) overlays.push(null);
  return overlays as FourclipState['overlays'];
}

function audioState(value: unknown): FourclipAudio {
  const audio = record(value);
  return {
    channels: Array.isArray(audio.channels) ? (audio.channels as AudioChannel[]) : [],
    buses: Array.isArray(audio.buses) ? (audio.buses as AudioBus[]) : [],
  };
}

function applyTallies(inputs: FourclipInput[], program: FourclipInput | null, preview: FourclipInput | null, overlays: FourclipState['overlays']): FourclipInput[] {
  const onProgram = new Set([program?.id, ...overlays.map((input) => input?.id)].filter((id): id is number => typeof id === 'number'));
  return inputs.map((input) => ({
    ...input,
    state: onProgram.has(input.id) ? 'program' : preview?.id === input.id ? 'preview' : 'off',
  }));
}

function applyFullState(state: FourclipState, raw: unknown): FourclipState {
  const next = record(raw);
  const inputs = Array.isArray(next.inputs) ? (next.inputs as FourclipInput[]) : [];
  const program = (next.program as FourclipInput | null | undefined) ?? null;
  const preview = (next.preview as FourclipInput | null | undefined) ?? null;
  const overlays = overlayChannels(next.overlays);
  return {
    ...state,
    program,
    preview,
    overlays,
    ftb: Boolean(next.ftb),
    recording: Boolean(next.recording),
    streaming: Boolean(next.streaming),
    multiCorder: Boolean(next.multiCorder),
    replay: Boolean(next.replay),
    inputs: applyTallies(inputs, program, preview, overlays),
    audio: audioState(next.audio),
    transitions: Array.isArray(next.transitions) ? (next.transitions as Transition[]) : [],
    hymn: isHymnalState(next.hymnal) ? state.hymn : null,
    ...(typeof next.project === 'string' ? { project: next.project } : {}),
    ...(typeof next.host === 'string' ? { host: next.host } : {}),
    ...(typeof next.httpPort === 'number' || next.httpPort === null ? { httpPort: next.httpPort } : {}),
    ...(typeof next.wsPort === 'number' || next.wsPort === null ? { wsPort: next.wsPort } : {}),
    hymnal: isHymnalState(next.hymnal) ? next.hymnal : null,
  };
}

function isHymnalState(value: unknown): value is HymnalState {
  if (value === null || typeof value !== 'object') return false;
  const hymnal = value as Partial<HymnalState>;
  return typeof hymnal.presentation === 'string' && Array.isArray(hymnal.queue);
}

function hymnFrom(data: UnknownRecord): HymnChanged | null {
  if (typeof data.number !== 'number' || typeof data.stanza !== 'number') return null;
  return {
    presentation: String(data.presentation ?? ''),
    hymnal: String(data.hymnal ?? ''),
    number: data.number,
    title: String(data.title ?? ''),
    stanza: data.stanza,
    stanzas: typeof data.stanzas === 'number' ? data.stanzas : 0,
    chorus: Boolean(data.chorus),
    text: String(data.text ?? ''),
    lines: String(data.lines ?? data.text ?? ''),
  };
}

export function reduceFourclipState(state: FourclipState, message: unknown): FourclipState {
  const incoming = record(message);
  if (incoming.type === 'state') return applyFullState(state, incoming.state);
  if (incoming.type !== 'event') return state;

  const data = record(incoming.data);
  let next = state;
  switch (incoming.event) {
    case 'program':
      next = { ...state, program: (data.input as FourclipInput | null | undefined) ?? null };
      break;
    case 'preview':
      next = { ...state, preview: (data.input as FourclipInput | null | undefined) ?? null };
      break;
    case 'overlays':
      next = { ...state, overlays: overlayChannels(data.overlays) };
      break;
    case 'ftb':
      next = { ...state, ftb: Boolean(data.active) };
      break;
    case 'recording':
      next = { ...state, recording: Boolean(data.active) };
      break;
    case 'streaming':
      next = { ...state, streaming: Boolean(data.active) };
      break;
    case 'multiCorder':
      next = { ...state, multiCorder: Boolean(data.active) };
      break;
    case 'replay':
      next = { ...state, replay: Boolean(data.active) };
      break;
    case 'inputs':
      next = { ...state, inputs: Array.isArray(data.inputs) ? (data.inputs as FourclipInput[]) : [] };
      break;
    case 'audio':
      next = { ...state, audio: audioState(data) };
      break;
    case 'transitions':
      next = { ...state, transitions: Array.isArray(data.transitions) ? (data.transitions as Transition[]) : [] };
      break;
    case 'project':
      if (typeof data.project === 'string') next = { ...state, project: data.project };
      break;
    case 'hymnal':
      next = { ...state, hymnal: data.hymnal === null ? null : isHymnalState(data.hymnal) ? data.hymnal : state.hymnal, ...(data.hymnal === null ? { hymn: null } : {}) };
      break;
    case 'hymn.changed': {
      const hymn = hymnFrom(data);
      if (hymn) next = { ...state, hymn };
      break;
    }
    default:
      return state;
  }

  return { ...next, inputs: applyTallies(next.inputs, next.program, next.preview, next.overlays) };
}
