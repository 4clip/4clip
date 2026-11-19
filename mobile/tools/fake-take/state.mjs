export const PROJECT_NAME = 'Evento de domingo';
export const COMPUTER_NAME = 'Take de demonstração';

export function createInitialState() {
  const inputs = createInputs();
  return {
    projectName: PROJECT_NAME,
    computerName: COMPUTER_NAME,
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
  const chorus = stanza === 3;
  return {
    presentation: 'main',
    hymnal: 'Harpa Cristã',
    number: 15,
    title: 'Conversão',
    stanza,
    stanzas: 4,
    chorus,
    text: chorus
      ? 'Foi na cruz, foi na cruz,\nQue um dia eu vi\nMeu pecado castigado em Jesus.'
      : `Estrofe ${stanza}: Oh! quão cego andei e perdido vaguei,\nLonge, longe do meu Salvador.`,
  };
}
