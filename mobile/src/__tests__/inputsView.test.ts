import type { FourclipInput, Transition } from '../api/protocol';
import { autoFadeMs, effectiveFilter, gridItemWidth, groupOf, visibleFilters } from '../screens/inputsView';

function input(id: number, kind: FourclipInput['kind']): FourclipInput {
  return { id, number: id, name: `Input ${id}`, kind, state: 'off' } as FourclipInput;
}

function transition(number: number, kind: string, durationMs: number): Transition {
  return { number, name: kind, kind, durationMs };
}

describe('inputsView', () => {
  it('agrupa vídeo, imagem e lista como mídia e o resto como outros', () => {
    expect(groupOf('camera')).toBe('camera');
    expect(groupOf('screen')).toBe('screen');
    expect(groupOf('video')).toBe('media');
    expect(groupOf('image')).toBe('media');
    expect(groupOf('list')).toBe('media');
    expect(groupOf('slides')).toBe('other');
    expect(groupOf('plugin')).toBe('other');
  });

  it('mostra "Todos" sempre e esconde os filtros sem inputs', () => {
    const inputs = [input(1, 'camera'), input(2, 'camera'), input(3, 'video')];
    expect(visibleFilters(inputs)).toEqual([
      { filter: 'all', count: 3 },
      { filter: 'camera', count: 2 },
      { filter: 'media', count: 1 },
    ]);
    expect(visibleFilters([])).toEqual([{ filter: 'all', count: 0 }]);
  });

  it('volta para "Todos" quando o filtro escolhido fica sem inputs', () => {
    const inputs = [input(1, 'camera')];
    expect(effectiveFilter('camera', inputs)).toBe('camera');
    expect(effectiveFilter('screen', inputs)).toBe('all');
    expect(effectiveFilter('all', [])).toBe('all');
  });

  it('usa a duração da transição 1 no AUTO quando ela é um fade', () => {
    expect(autoFadeMs([transition(1, 'Fade', 800), transition(2, 'Fade', 300)])).toBe(800);
    expect(autoFadeMs([transition(1, 'Stinger', 1200)])).toBe(500);
    expect(autoFadeMs([])).toBe(500);
  });

  it('divide a largura em colunas descontando os espaços', () => {
    expect(gridItemWidth(358, 3, 8)).toBe(114);
    expect(gridItemWidth(100, 1, 8)).toBe(100);
  });
});
