import { Buffer } from 'node:buffer';

const JPEG = Buffer.from(
  '/9j/4AAQSkZJRgABAQAAAQABAAD/2wBDAP//////////////////////////////////////////////////////////////////////////////////////2wBDAf//////////////////////////////////////////////////////////////////////////////////////wAARCAABAAEDASIAAhEBAxEB/8QAFQABAQAAAAAAAAAAAAAAAAAAAAb/xAAUEAEAAAAAAAAAAAAAAAAAAAAA/9oADAMBAAIQAxAAAAH/AP/EABQQAQAAAAAAAAAAAAAAAAAAAAD/2gAIAQEAAQUCf//EABQRAQAAAAAAAAAAAAAAAAAAAAD/2gAIAQMBAT8B/8QAFBEBAAAAAAAAAAAAAAAAAAAAA//aAAgBAgEBPwH/xAAUEAEAAAAAAAAAAAAAAAAAAAAA/9oACAEBAAY/Av/EABQQAQAAAAAAAAAAAAAAAAAAAAD/2gAIAQEAAT8h/9oADAMBAAIRAxEAPwD/2Q==',
  'base64',
);

export function handleSnapshot(request, response, tokens) {
  const url = new URL(request.url ?? '/', 'http://localhost');
  if (request.method !== 'GET' || url.pathname !== '/api/v1/snapshot') return false;
  const token = request.headers.authorization?.match(/^Bearer\s+(.+)$/i)?.[1];
  if (!token || !tokens.has(token)) return writeJson(response, 401, { ok: false, error: 'Token de acesso ausente ou inválido.' });
  const target = url.searchParams.get('target');
  const input = url.searchParams.get('input');
  if (!['program', 'preview'].includes(target ?? '') && !/^id:\d+$/.test(input ?? '')) {
    return writeJson(response, 400, { ok: false, error: 'Informe target=program|preview ou input=id:N.' });
  }
  response.writeHead(200, { 'Content-Type': 'image/jpeg', 'Cache-Control': 'no-store', 'Content-Length': JPEG.length });
  response.end(JPEG);
  return true;
}

function writeJson(response, status, body) {
  const encoded = Buffer.from(JSON.stringify(body));
  response.writeHead(status, { 'Content-Type': 'application/json; charset=utf-8', 'Content-Length': encoded.length });
  response.end(encoded);
  return true;
}
