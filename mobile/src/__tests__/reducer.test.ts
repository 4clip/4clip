import { emptyFourclipState, reduceFourclipState } from '../api/reducer';
import type { FourclipInput, FourclipState } from '../api/protocol';

const camera: FourclipInput = { id: 1, number: 1, name: 'Câmera Púlpito', kind: 'camera', state: 'program' };
const slides: FourclipInput = { id: 4, number: 4, name: 'Boas-vindas', kind: 'slides', state: 'preview' };
const starting: FourclipState = {
  ...emptyFourclipState,
  inputs: [camera, slides],
  program: camera,
  preview: slides,
};

describe('reduceFourclipState', () => {
  it('aplica o state completo e mantém os quatro overlays', () => {
    const next = reduceFourclipState(emptyFourclipState, {
      type: 'state',
      state: {
        program: camera,
        preview: slides,
        overlays: [null, camera],
        ftb: true,
        recording: true,
        streaming: false,
        multiCorder: true,
        replay: false,
        inputs: [camera, slides],
        audio: { channels: [{ number: 1, name: 'Master', master: true, volume: 80, volumeDb: -1.9, muted: false, buses: [] }], buses: [{ bus: 'A', name: 'Retorno', active: true }] },
        transitions: [{ number: 1, name: 'Fade', kind: 'Fade', durationMs: 500 }],
        project: 'Evento especial', host: '4clip do salão', httpPort: null, wsPort: 4600,
        hymnal: { presentation: 'main', input: 8, hymnal: 'Hinário', number: 15, title: 'Conversão', stanza: 2, stanzas: 4, chorus: false, end: false, text: 'Linha 1', lines: 'Linha 1\nLinha 2', hidden: false, queue: [] },
      },
    });
    expect(next).toMatchObject({ ftb: true, recording: true, multiCorder: true, replay: false });
    expect(next.overlays).toHaveLength(4);
    expect(next.inputs.map((input) => input.state)).toEqual(['program', 'preview']);
    expect(next.audio.channels[0].volumeDb).toBe(-1.9);
    expect(next.transitions[0].durationMs).toBe(500);
    expect(next).toMatchObject({ project: 'Evento especial', host: '4clip do salão', httpPort: null, wsPort: 4600 });
    expect(next.hymnal?.lines).toBe('Linha 1\nLinha 2');
  });

  it('aplica evento program', () => {
    const next = reduceFourclipState(starting, { type: 'event', event: 'program', data: { input: slides } });
    expect(next.program?.id).toBe(4);
    expect(next.inputs.find((input) => input.id === 4)?.state).toBe('program');
    expect(next.inputs.find((input) => input.id === 1)?.state).toBe('off');
  });

  it('aplica evento preview', () => {
    const titles: FourclipInput = { id: 7, number: 3, name: 'Avisos', kind: 'title', state: 'off' };
    const withTitles = { ...starting, inputs: [camera, slides, titles] };
    const next = reduceFourclipState(withTitles, { type: 'event', event: 'preview', data: { input: titles } });
    expect(next.preview?.id).toBe(7);
    expect(next.inputs.find((input) => input.id === 7)?.state).toBe('preview');
    expect(next.inputs.find((input) => input.id === 4)?.state).toBe('off');
  });

  it('mantém o tally program quando o input no ar também está no preview', () => {
    const next = reduceFourclipState(starting, { type: 'event', event: 'preview', data: { input: camera } });
    expect(next.inputs.find((input) => input.id === 1)?.state).toBe('program');
  });

  it('aplica troca de overlays e inclui o tally no ar', () => {
    const next = reduceFourclipState(starting, { type: 'event', event: 'overlays', data: { overlays: [null, slides] } });
    expect(next.overlays[1]?.id).toBe(4);
    expect(next.inputs.find((input) => input.id === 4)?.state).toBe('program');
  });

  it.each([
    ['ftb', 'ftb'],
    ['recording', 'recording'],
    ['streaming', 'streaming'],
    ['multiCorder', 'multiCorder'],
    ['replay', 'replay'],
  ])('aplica evento %s', (event, field) => {
    const next = reduceFourclipState(starting, { type: 'event', event, data: { active: true } });
    expect(next[field as keyof FourclipState]).toBe(true);
  });

  it('aplica evento inputs e recalcula o tally', () => {
    const newInput: FourclipInput = { id: 8, number: 1, name: 'Câmera nova', kind: 'camera', state: 'off' };
    const next = reduceFourclipState(starting, { type: 'event', event: 'inputs', data: { inputs: [newInput, slides] } });
    expect(next.inputs).toEqual([{ ...newInput, state: 'off' }, { ...slides, state: 'preview' }]);
  });

  it('aplica evento audio', () => {
    const audio = { channels: [{ number: 2, name: 'Mic', master: false, volume: 50, volumeDb: -6, muted: true, buses: ['M'] }], buses: [] };
    const next = reduceFourclipState(starting, { type: 'event', event: 'audio', data: audio });
    expect(next.audio).toEqual(audio);
  });

  it('aplica evento transitions', () => {
    const transitions = [{ number: 1, name: 'Cut', kind: 'Cut', durationMs: 0 }];
    const next = reduceFourclipState(starting, { type: 'event', event: 'transitions', data: { transitions } });
    expect(next.transitions).toEqual(transitions);
  });

  it('aplica evento hymn.changed do plugin', () => {
    const next = reduceFourclipState(starting, {
      type: 'event',
      event: 'hymn.changed',
      data: { presentation: 'main', hymnal: 'Hinário', number: 15, title: 'Título recebido', stanza: 2, stanzas: 4, chorus: false, text: 'Texto recebido pelo plugin', lines: 'Texto recebido pelo plugin\nSegunda linha' },
    });
    expect(next.hymn).toEqual({ presentation: 'main', hymnal: 'Hinário', number: 15, title: 'Título recebido', stanza: 2, stanzas: 4, chorus: false, text: 'Texto recebido pelo plugin', lines: 'Texto recebido pelo plugin\nSegunda linha' });
  });

  it('atualiza projeto e apresentação do evento', () => {
    const withHymn = reduceFourclipState(starting, { type: 'event', event: 'hymnal', data: { hymnal: { presentation: 'main', input: 8, hymnal: 'Hinário', number: 15, title: 'Título', stanza: 1, stanzas: 2, chorus: false, end: false, text: 'Linha', lines: 'Linha', hidden: false, queue: [] } } });
    expect(reduceFourclipState(withHymn, { type: 'event', event: 'project', data: { project: 'Evento novo' } })).toMatchObject({ project: 'Evento novo' });
    expect(reduceFourclipState(withHymn, { type: 'event', event: 'hymnal', data: { hymnal: null } })).toMatchObject({ hymnal: null, hymn: null });
  });

  it('ignora evento desconhecido sem alterar a referência', () => {
    expect(reduceFourclipState(starting, { type: 'event', event: 'unknown.event', data: {} })).toBe(starting);
  });
});
