import { decibels } from './state.mjs';

export const AUDIO_FUNCTIONS = new Set([
  'setvolume', 'audio', 'audioon', 'audiooff', 'audiobus', 'audiobuson', 'audiobusoff',
  'setmastervolume', 'masteraudio', 'masteraudioon', 'masteraudiooff',
  ...['A', 'B', 'C', 'D', 'E'].flatMap((bus) => [`bus${bus.toLowerCase()}audio`, `bus${bus.toLowerCase()}audioon`, `bus${bus.toLowerCase()}audiooff`]),
]);

export function runAudioFunction(context, name, params) {
  const normalized = name.toLowerCase();
  if (normalized === 'setmastervolume') return setVolume(context, context.state.audio.channels[0], params.value);
  if (normalized === 'masteraudio' || normalized === 'masteraudioon' || normalized === 'masteraudiooff') {
    return setMute(context, context.state.audio.channels[0], normalized);
  }
  const busCommand = normalized.match(/^bus([a-e])audio(on|off)?$/);
  if (busCommand) return setBusActive(context, busCommand[1].toUpperCase(), busCommand[2]);
  if (normalized === 'setvolume') return setVolume(context, resolveChannel(context.state, params.input), params.value);
  if (['audio', 'audioon', 'audiooff'].includes(normalized)) {
    return setMute(context, resolveChannel(context.state, params.input), normalized);
  }
  if (['audiobus', 'audiobuson', 'audiobusoff'].includes(normalized)) {
    return setChannelBus(context, resolveChannel(context.state, params.input), params.value, normalized);
  }
  return failure(`Função de áudio desconhecida: ${name}`);
}

function setVolume(context, channel, value) {
  if (!channel) return failure('Canal de áudio não encontrado.');
  const volume = Number(value);
  if (!Number.isFinite(volume) || volume < 0 || volume > 100) return failure('Volume deve ficar entre 0 e 100.');
  if (channel.volume === volume) return success();
  channel.volume = volume;
  channel.volumeDb = decibels(volume);
  emitAudio(context);
  return success();
}

function setMute(context, channel, action) {
  if (!channel) return failure('Canal de áudio não encontrado.');
  const muted = action === 'audio' ? !channel.muted : action.endsWith('off');
  if (channel.muted === muted) return success();
  channel.muted = muted;
  emitAudio(context);
  return success();
}

function setChannelBus(context, channel, value, action) {
  if (!channel) return failure('Canal de áudio não encontrado.');
  const bus = String(value ?? '').toUpperCase();
  if (!['M', 'A', 'B', 'C', 'D', 'E'].includes(bus)) return failure(`Bus inválido: ${bus}`);
  const active = bus === 'M' || context.state.audio.buses.find((item) => item.bus === bus)?.active;
  const sends = channel.buses;
  const hasBus = sends.includes(bus);
  const enable = action === 'audiobus' ? !hasBus : action.endsWith('on');
  if (enable && !active) return failure(`O bus ${bus} está desligado.`);
  if (enable === hasBus) return success();
  channel.buses = enable ? [...new Set([...sends, bus])] : sends.filter((item) => item !== bus);
  emitAudio(context);
  return success();
}

function setBusActive(context, bus, suffix) {
  const entry = context.state.audio.buses.find((item) => item.bus === bus);
  if (!entry) return failure(`Bus ${bus} não encontrado.`);
  const active = suffix ? suffix === 'on' : !entry.active;
  if (entry.active === active) return success();
  entry.active = active;
  emitAudio(context);
  return success();
}

function resolveChannel(state, value) {
  if (value === undefined) return null;
  const number = typeof value === 'number' ? value : /^\d+$/.test(String(value)) ? Number(value) : null;
  return state.audio.channels.find((channel) => number !== null
    ? channel.number === number
    : channel.name.toLowerCase() === String(value).toLowerCase());
}

function emitAudio(context) {
  context.emit('audio', context.state.audio);
}

function success() { return { ok: true }; }
function failure(error) { return { ok: false, error }; }
