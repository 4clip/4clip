import { AUDIO_FUNCTIONS, runAudioFunction } from './audio.mjs';
import { INPUT_FUNCTIONS, runInputFunction } from './inputs.mjs';
import { HYMN_FUNCTIONS, runHymnFunction } from './hymnal.mjs';

const BROADCAST_FUNCTIONS = new Set([
  'startrecording', 'stoprecording', 'startstreaming', 'stopstreaming',
  'startmulticorder', 'stopmulticorder', 'savereplay',
]);

export function permissionForFunction(name) {
  const normalized = name.toLowerCase();
  if (normalized === 'hymnsearch') return 'read';
  if (AUDIO_FUNCTIONS.has(normalized)) return 'audio';
  if (INPUT_FUNCTIONS.has(normalized)) return 'inputs';
  if (HYMN_FUNCTIONS.has(normalized)) return 'inputs';
  if (BROADCAST_FUNCTIONS.has(normalized)) return 'broadcast';
  return null;
}

export function runFunction(context, name, params) {
  const normalized = name.toLowerCase();
  if (INPUT_FUNCTIONS.has(normalized)) return runInputFunction(context, name, params);
  if (HYMN_FUNCTIONS.has(normalized)) return runHymnFunction({ ...context, options: context.options }, name, params);
  if (AUDIO_FUNCTIONS.has(normalized)) return runAudioFunction(context, name, params);
  if (BROADCAST_FUNCTIONS.has(normalized)) return runBroadcastFunction(context, normalized);
  return { ok: false, error: `Função desconhecida: ${name}` };
}

function runBroadcastFunction(context, name) {
  if (name === 'savereplay') {
    return context.state.replay
      ? { ok: true }
      : { ok: false, error: 'O replay está desligado.' };
  }
  const [field, active] = {
    startrecording: ['recording', true], stoprecording: ['recording', false],
    startstreaming: ['streaming', true], stopstreaming: ['streaming', false],
    startmulticorder: ['multiCorder', true], stopmulticorder: ['multiCorder', false],
  }[name];
  if (context.state[field] !== active) {
    context.state[field] = active;
    context.emit(field, { active });
  }
  return { ok: true };
}
