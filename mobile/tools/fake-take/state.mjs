export const PROJECT_NAME = 'Evento de domingo';
export const COMPUTER_NAME = 'Take de demonstração';

export function createInitialState() {
  const inputs = createInputs();
  return {
    project: PROJECT_NAME,
    host: COMPUTER_NAME,
    httpPort: null,
    wsPort: null,
    program: inputs[0],
    preview: inputs[2],
    overlays: [null, null, null, null],
    ftb: false,
    recording: false,
    streaming: false,
    multiCorder: false,
    replay: true,
    inputs,
    audio: createAudio(),
    transitions: createTransitions(),
    hymnal: createHymnalState(),
  };
}

function createInputs() {
  return [
    { id: 1, number: 1, name: 'Câmera Púlpito', kind: 'camera', state: 'program' },
    { id: 2, number: 2, name: 'Câmera Geral', kind: 'camera', state: 'off' },
    { id: 3, number: 3, name: 'Slides', kind: 'slides', state: 'preview' },
    { id: 4, number: 4, name: 'Vídeo de abertura', kind: 'video', state: 'off' },
    { id: 5, number: 5, name: 'Título do evento', kind: 'title', state: 'off' },
    { id: 6, number: 6, name: 'Fundo azul', kind: 'image', state: 'off' },
    { id: 7, number: 7, name: 'Navegador', kind: 'browser', state: 'off' },
    { id: 8, number: 8, name: 'Meu Hinário', kind: 'plugin', state: 'off' },
  ];
}

function createAudio() {
  const channels = [
    channel(1, 'Master', true, 80, false, []),
    channel(2, 'Microfone do púlpito', false, 72, false, ['M', 'A']),
    channel(3, 'Microfone sem fio', false, 58, false, ['M']),
    channel(4, 'Banda', false, 64, false, ['M', 'B']),
    channel(5, 'Computador', false, 50, false, ['M', 'C']),
    channel(6, 'Retorno', false, 38, true, ['A']),
  ];
  return {
    channels,
    buses: ['A', 'B', 'C', 'D', 'E'].map((bus, index) => ({
      bus,
      name: ['Retorno do palco', 'Música', '', '', ''][index],
      active: index < 2,
    })),
  };
}

function createTransitions() {
  return [
    { number: 1, name: 'Fade', kind: 'Fade', durationMs: 500 },
    { number: 2, name: 'Stinger 1', kind: 'Stinger', durationMs: 1200 },
    { number: 3, name: 'Wipe', kind: 'Wipe', durationMs: 800 },
    { number: 4, name: 'Stinger 2', kind: 'Stinger', durationMs: 1200 },
  ];
}

function channel(number, name, master, volume, muted, buses) {
  return { number, name, master, volume, volumeDb: decibels(volume), muted, buses };
}

export function decibels(volume) {
  return volume <= 0 ? -60 : Math.max(-60, Math.round(20 * Math.log10(volume / 100) * 10) / 10);
}

export function refreshTallies(state) {
  const liveIds = new Set([state.program?.id, ...state.overlays.map((input) => input?.id)]);
  for (const input of state.inputs) {
    input.state = liveIds.has(input.id) ? 'program' : state.preview?.id === input.id ? 'preview' : 'off';
  }
}

export function currentHymn(stanza = 1) {
  return hymnChanged(createHymnalState({ stanza, chorus: stanza === 3 }));
}

const HYMNS = new Map([
  [15, { hymnal: 'Harpa Cristã', title: 'Conversão', stanzas: [
    'Oh! quão cego andei e perdido vaguei,\nLonge, longe do meu Salvador.',
    'Mas do céu veio um dia uma luz,\nQue me trouxe para Jesus.',
    'Agora, em paz, eu sigo a Jesus,\nQue me guia em seu amor.',
    'Quando a noite chegar ao fim,\nCantarei ao meu Salvador.',
  ], chorus: 'Foi na cruz, foi na cruz,\nQue um dia eu vi\nMeu pecado castigado em Jesus.' }],
  [291, { hymnal: 'Harpa Cristã', title: 'Rocha eterna', stanzas: [
    'Rocha eterna, meu Jesus,\nQuero em ti me esconder.',
    'Quando a tempestade vem,\nTu me guardas com poder.',
    'És abrigo e salvação,\nFirme rocha em meu viver.',
  ], chorus: 'Em Jesus seguro estou,\nSeu amor me sustentou.' }],
]);

export function lookupHymn(number) {
  return HYMNS.get(number) ?? null;
}

export function createHymnalState(options = {}) {
  const number = options.number ?? 15;
  const hymn = HYMNS.get(number);
  const stanza = options.stanza ?? 1;
  const chorus = Boolean(options.chorus);
  const end = Boolean(options.end);
  const queue = options.queue ?? [
    { hymnal: 'Harpa Cristã', number: 15, title: 'Conversão', current: number === 15 },
    { hymnal: 'Harpa Cristã', number: 291, title: 'Rocha eterna', current: number === 291 },
  ];
  const lines = !hymn || end ? '' : chorus ? hymn.chorus : hymn.stanzas[Math.max(0, stanza - 1)] ?? '';
  return {
    presentation: 'main', input: 8, hymnal: hymn?.hymnal ?? null, number: hymn ? number : null,
    title: hymn?.title ?? null, stanza, stanzas: hymn?.stanzas.length ?? 0, chorus, end,
    text: lines.split('\n')[0] ?? '', lines, hidden: Boolean(options.hidden), queue: queue.map((item) => ({ ...item })),
  };
}

export function hymnChanged(hymnal) {
  if (!hymnal || hymnal.number === null) return null;
  return {
    presentation: hymnal.presentation,
    hymnal: hymnal.hymnal ?? '',
    number: hymnal.number,
    title: hymnal.title ?? '',
    stanza: hymnal.stanza,
    stanzas: hymnal.stanzas,
    chorus: hymnal.chorus,
    text: hymnal.text,
    lines: hymnal.lines,
  };
}
