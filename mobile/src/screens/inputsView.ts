import type { FourclipInput, InputKind, Transition } from '../api/protocol';

export type InputFilter = 'all' | 'camera' | 'screen' | 'media' | 'other';

const filterOrder: InputFilter[] = ['all', 'camera', 'screen', 'media', 'other'];
const DefaultFadeMs = 500;

export function groupOf(kind: InputKind): Exclude<InputFilter, 'all'> {
  if (kind === 'camera') return 'camera';
  if (kind === 'screen') return 'screen';
  if (kind === 'video' || kind === 'image' || kind === 'list') return 'media';
  return 'other';
}

export function matchesFilter(input: FourclipInput, filter: InputFilter): boolean {
  return filter === 'all' || groupOf(input.kind) === filter;
}

/** Filtros que valem a pena mostrar: "Todos" sempre, os outros só quando têm algum input. */
export function visibleFilters(inputs: readonly FourclipInput[]): { filter: InputFilter; count: number }[] {
  return filterOrder
    .map((filter) => ({ filter, count: inputs.filter((input) => matchesFilter(input, filter)).length }))
    .filter(({ filter, count }) => filter === 'all' || count > 0);
}

/** Volta para "Todos" quando o filtro escolhido ficou sem inputs (o 4clip removeu o último). */
export function effectiveFilter(filter: InputFilter, inputs: readonly FourclipInput[]): InputFilter {
  return inputs.some((input) => matchesFilter(input, filter)) ? filter : 'all';
}

/** Duração do fade do botão AUTO: a da transição 1 quando ela é um Fade; senão, meio segundo. */
export function autoFadeMs(transitions: readonly Transition[]): number {
  const first = transitions.find((transition) => transition.number === 1);
  return first?.kind === 'Fade' ? first.durationMs : DefaultFadeMs;
}

/** Largura de cada card numa grade de `columns` colunas com `gap` entre elas. */
export function gridItemWidth(containerWidth: number, columns: number, gap: number): number {
  return Math.floor((containerWidth - gap * (columns - 1)) / columns);
}
