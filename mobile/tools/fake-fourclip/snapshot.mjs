import { Buffer } from 'node:buffer';
import { existsSync, readFileSync } from 'node:fs';
import { join } from 'node:path';

const JPEG = Buffer.from(
  '/9j/4AAQSkZJRgABAQAAAQABAAD/2wBDAP//////////////////////////////////////////////////////////////////////////////////////2wBDAf//////////////////////////////////////////////////////////////////////////////////////wAARCAABAAEDASIAAhEBAxEB/8QAFQABAQAAAAAAAAAAAAAAAAAAAAb/xAAUEAEAAAAAAAAAAAAAAAAAAAAA/9oADAMBAAIQAxAAAAH/AP/EABQQAQAAAAAAAAAAAAAAAAAAAAD/2gAIAQEAAQUCf//EABQRAQAAAAAAAAAAAAAAAAAAAAD/2gAIAQMBAT8B/8QAFBEBAAAAAAAAAAAAAAAAAAAAA//aAAgBAgEBPwH/xAAUEAEAAAAAAAAAAAAAAAAAAAAA/9oACAEBAAY/Av/EABQQAQAAAAAAAAAAAAAAAAAAAAD/2gAIAQEAAT8h/9oADAMBAAIRAxEAPwD/2Q==',
  'base64',
);
const WIDTHS = [160, 320, 480, 640];

export function createSnapshotHandlerState() {
  return { requested: new Set() };
}

export function handleSnapshot(request, response, tokens, state, config, handlerState = config.snapshotState) {
  const url = new URL(request.url ?? '/', 'http://localhost');
  if (url.pathname !== '/api/v1/snapshot') return false;
  if (request.method !== 'GET') return writeJson(response, 405, { ok: false, error: 'Use GET.' }, { Allow: 'GET' });
  const token = request.headers.authorization?.match(/^Bearer\s+(.+)$/i)?.[1];
  const tokenInfo = token ? tokens.get(token) : null;
  if (!tokenInfo) return writeJson(response, 401, { ok: false, error: 'Token de acesso ausente ou inválido.' });
  if (!tokenInfo.permissions.includes('read')) return writeJson(response, 403, { ok: false, code: 'forbidden', error: 'Este token não tem permissão de leitura.' });

  const target = url.searchParams.get('target');
  const input = url.searchParams.get('input');
  if (target !== null && input !== null) return writeJson(response, 400, { ok: false, error: 'Use target ou input, não ambos.' });
  if (target !== null && !['program', 'preview'].includes(target)) return writeJson(response, 400, { ok: false, error: `Alvo desconhecido: ${target}` });
  const targetKey = target === 'program' || target === 'preview' ? target : normalizeInput(state, input);
  if (!targetKey) return writeJson(response, 400, { ok: false, error: 'Informe target=program|preview ou input=id:N.' });
  const width = Number(url.searchParams.get('w') ?? 480);
  if (!Number.isFinite(width) || width <= 0) return writeJson(response, 400, { ok: false, error: 'w deve ser um número positivo.' });
  if (targetKey.startsWith('input:') && !state.inputs.some((item) => item.id === Number(targetKey.slice(6)))) {
    return writeJson(response, 404, { ok: false, error: `Input não encontrado: ${input ?? ''}` });
  }
  if (config.noSnapshots) return writeJson(response, 503, { ok: false, code: 'not_available', error: 'Este motor de vídeo não gera imagens.' }, { 'Retry-After': '30' });

  if (!handlerState.requested.has(targetKey)) {
    handlerState.requested.add(targetKey);
    return writeJson(response, 503, { ok: false, error: 'Ainda sem imagem deste alvo; tente de novo em instantes.' }, { 'Retry-After': '1' });
  }
  const outputWidth = WIDTHS.find((step) => step >= Math.round(width)) ?? 640;
  const image = imageFor(state, targetKey, config.snapshotDir);
  response.writeHead(200, {
    'Content-Type': 'image/jpeg',
    'Cache-Control': 'no-store',
    'Content-Length': image.length,
    'X-Snapshot-Width': outputWidth,
  });
  response.end(image);
  return true;
}

// Com --snapshot-dir, entrega <número do input>.jpg da pasta (program/preview seguem o input no ar).
function imageFor(state, targetKey, snapshotDir) {
  if (!snapshotDir) return JPEG;
  const input = targetKey.startsWith('input:')
    ? state.inputs.find((item) => item.id === Number(targetKey.slice(6)))
    : state.inputs.find((item) => item.id === state[targetKey]?.id);
  const file = input ? join(snapshotDir, `${input.number}.jpg`) : null;
  return file && existsSync(file) ? readFileSync(file) : JPEG;
}

function normalizeInput(state, input) {
  if (input === null) return null;
  const idRef = input.match(/^id:(\d+)$/);
  if (idRef) return `input:${Number(idRef[1])}`;
  if (/^\d+$/.test(input)) {
    const found = state.inputs.find((item) => item.number === Number(input));
    return found ? `input:${found.id}` : `input:${Number(input)}`;
  }
  const found = state.inputs.find((item) => item.name === input);
  return found ? `input:${found.id}` : null;
}

function writeJson(response, status, body, headers = {}) {
  const encoded = Buffer.from(JSON.stringify(body));
  response.writeHead(status, { 'Content-Type': 'application/json; charset=utf-8', 'Content-Length': encoded.length, ...headers });
  response.end(encoded);
  return true;
}
