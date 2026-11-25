import { refreshTallies } from './state.mjs';

export const INPUT_FUNCTIONS = new Set([
  'cut', 'fade', 'quickplay', 'transition', 'previewinput', 'cutdirect',
  'overlayinput1', 'overlayinput2', 'overlayinput3', 'overlayinput4',
  'overlayinput1in', 'overlayinput2in', 'overlayinput3in', 'overlayinput4in',
  'overlayinput1out', 'overlayinput2out', 'overlayinput3out', 'overlayinput4out',
  'overlayinputalloff', 'fadetoblack', 'nextitem', 'previousitem',
  ...[1, 2, 3, 4].flatMap((number) => [
    `transition${number}`, `stinger${number}`,
    `settransitioneffect${number}`, `settransitionduration${number}`,
  ]),
]);

export function runInputFunction(context, name, params) {
  const normalized = name.toLowerCase();
  if (normalized === 'previewinput') return previewInput(context, params.input);
  if (normalized === 'cutdirect') return cutDirect(context, params.input);
  if (['cut', 'fade', 'quickplay', 'transition'].includes(normalized)) {
    return transition(context, normalized, params);
  }
  if (/^transition[1-4]$/.test(normalized)) return transition(context, normalized, params);
  if (/^stinger[1-4]$/.test(normalized)) return stinger(context, normalized, params);
  if (/^settransitioneffect[1-4]$/.test(normalized)) return setTransitionEffect(context, normalized, params.value);
  if (/^settransitionduration[1-4]$/.test(normalized)) return setTransitionDuration(context, normalized, params.value);
  if (normalized === 'fadetoblack') return toggleFtb(context.state, context.emit);
  if (normalized === 'overlayinputalloff') return overlaysOff(context.state, context.emit);
  if (normalized.startsWith('overlayinput')) return overlay(context, normalized, params.input);
  if (normalized === 'nextitem' || normalized === 'previousitem') return moveListItem(context, normalized, params.input);
  return failure(`Função de input desconhecida: ${name}`);
}

function transition(context, name, params) {
  const selected = optionalInput(context.state, params.input);
  if (selected.error) return failure(selected.error);
  if (selected.input) updatePreview(context, selected.input);
  if (name === 'transition') {
    const transitionName = String(params.transition ?? '').toLowerCase();
    const item = context.state.transitions.find((entry) => entry.name.toLowerCase() === transitionName || entry.kind.toLowerCase() === transitionName);
    if (!item) return failure(`Transição não encontrada: ${params.transition ?? ''}`);
  }
  return cutPreview(context);
}

function stinger(context, name, params) {
  const number = Number(name.slice(-1));
  const stingers = context.state.transitions.filter((item) => item.kind === 'Stinger');
  if (!stingers[number - 1]) return failure(`Stinger ${number} não encontrado.`);
  const selected = optionalInput(context.state, params.input);
  if (selected.error) return failure(selected.error);
  if (selected.input) updatePreview(context, selected.input);
  return cutPreview(context);
}

function previewInput(context, value) {
  const selected = requiredInput(context.state, value);
  if (selected.error) return failure(selected.error);
  updatePreview(context, selected.input);
  return success();
}

function cutDirect(context, value) {
  const selected = requiredInput(context.state, value);
  if (selected.error) return failure(selected.error);
  if (context.state.program === selected.input) return success();
  context.state.program = selected.input;
  refreshTallies(context.state);
  context.emit('program', { input: context.state.program });
  return success();
}

function cutPreview(context) {
  if (!context.state.preview) return failure('Não há input no preview.');
  const previous = context.state.program;
  if (previous === context.state.preview) return success();
  context.state.program = context.state.preview;
  context.state.preview = previous;
  refreshTallies(context.state);
  context.emit('program', { input: context.state.program });
  context.emit('preview', { input: context.state.preview });
  return success();
}

function updatePreview(context, input) {
  if (context.state.preview === input) return;
  context.state.preview = input;
  refreshTallies(context.state);
  context.emit('preview', { input });
}

function overlay(context, name, value) {
  const number = Number(name.match(/overlayinput(\d)/)?.[1] ?? 0);
  const overlays = context.state.overlays;
  if (name.endsWith('out')) return setOverlay(context, number - 1, null);
  const selected = optionalInput(context.state, value);
  if (selected.error) return failure(selected.error);
  const input = selected.input ?? context.state.preview;
  if (!input) return failure('Não há input no preview.');
  if (name.endsWith('in')) return setOverlay(context, number - 1, input);
  return setOverlay(context, number - 1, overlays[number - 1] ? null : input);
}

function setOverlay(context, index, input) {
  if (context.state.overlays[index] === input) return success();
  context.state.overlays[index] = input;
  refreshTallies(context.state);
  context.emit('overlays', { overlays: context.state.overlays });
  return success();
}

function overlaysOff(state, emit) {
  if (state.overlays.every((input) => input === null)) return success();
  state.overlays = [null, null, null, null];
  refreshTallies(state);
  emit('overlays', { overlays: state.overlays });
  return success();
}

function toggleFtb(state, emit) {
  state.ftb = !state.ftb;
  emit('ftb', { active: state.ftb });
  return success();
}

function setTransitionEffect(context, name, value) {
  const entry = transitionAt(context.state, name);
  if (!entry) return failure('Transição não encontrada.');
  const kind = String(value ?? '');
  if (!['Cut', 'Fade', 'Merge', 'Wipe', 'Stinger'].includes(kind)) return failure(`Efeito inválido: ${kind}`);
  if (entry.kind === kind) return success();
  entry.kind = kind;
  if (kind === 'Cut') entry.durationMs = 0;
  renameTransitions(context.state.transitions);
  context.emit('transitions', { transitions: context.state.transitions });
  return success();
}

function setTransitionDuration(context, name, value) {
  const entry = transitionAt(context.state, name);
  const duration = Number(value);
  if (!entry) return failure('Transição não encontrada.');
  if (entry.kind === 'Cut') return failure('A transição Cut não tem duração.');
  if (!Number.isFinite(duration)) return failure('Duração inválida.');
  const nextDuration = Math.max(100, Math.min(10000, Math.round(duration)));
  if (entry.durationMs === nextDuration) return success();
  entry.durationMs = nextDuration;
  context.emit('transitions', { transitions: context.state.transitions });
  return success();
}

function renameTransitions(transitions) {
  const totals = new Map();
  const seen = new Map();
  for (const item of transitions) totals.set(item.kind, (totals.get(item.kind) ?? 0) + 1);
  for (const item of transitions) {
    const count = (seen.get(item.kind) ?? 0) + 1;
    seen.set(item.kind, count);
    item.name = totals.get(item.kind) > 1 ? `${item.kind} ${count}` : item.kind;
  }
}

function transitionAt(state, name) {
  const number = Number(name.match(/(\d)$/)?.[1] ?? 0);
  return state.transitions.find((item) => item.number === number);
}

function moveListItem(context, name, value) {
  const selected = optionalInput(context.state, value, context.state.program);
  if (selected.error) return failure(selected.error);
  if (!selected.input || !['list', 'slides'].includes(selected.input.kind)) return failure('O input não é uma Lista nem Slides.');
  const current = context.items.get(selected.input.id) ?? 0;
  context.items.set(selected.input.id, current + (name === 'nextitem' ? 1 : -1));
  return success();
}

function requiredInput(state, value) {
  if (value === undefined || value === '') return { error: 'O parâmetro input é obrigatório.' };
  return findInput(state, value);
}

function optionalInput(state, value, fallback = null) {
  return value === undefined ? { input: fallback } : findInput(state, value);
}

function findInput(state, value) {
  const byId = typeof value === 'string' && value.match(/^id:(\d+)$/i);
  const numeric = typeof value === 'number' ? value : typeof value === 'string' && /^\d+$/.test(value) ? Number(value) : null;
  const input = byId
    ? state.inputs.find((item) => item.id === Number(byId[1]))
    : numeric !== null
      ? state.inputs.find((item) => item.number === numeric)
      : state.inputs.find((item) => item.name === String(value));
  return input ? { input } : { error: `Input não encontrado: ${String(value)}` };
}

function success() { return { ok: true }; }
function failure(error) { return { ok: false, error }; }
