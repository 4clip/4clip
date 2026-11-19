import { WebSocket } from 'ws';
import { permissionForFunction, runFunction } from './functions.mjs';

export function handleAuthenticated(context, message, contexts, options) {
  if (message.type === 'ping') return send(context.socket, { type: 'pong', id: message.id });
  if (message.type === 'state') return sendState(context, message.id, options.state);
  if (message.type === 'function') return handleFunction(context, message, contexts, options);
  sendError(context.socket, 'unknown_type', `Tipo de mensagem desconhecido: ${String(message.type ?? '')}`, message.id);
}

export function emitEvent(contexts, event, data) {
  const message = { type: 'event', event, data };
  for (const context of contexts.values()) {
    if (context.authenticated && context.permissions.includes('read')) send(context.socket, message);
  }
}

export function setStreaming(state, contexts, active) {
  if (state.streaming === active) return;
  state.streaming = active;
  emitEvent(contexts, 'streaming', { active });
}

export function cutPreview(state, contexts) {
  if (!state.preview || state.preview === state.program) return;
  const previous = state.program;
  state.program = state.preview;
  state.preview = previous;
  updateTallies(state);
  emitEvent(contexts, 'program', { input: state.program });
  emitEvent(contexts, 'preview', { input: state.preview });
}

export function pingClients(contexts, authenticated) {
  for (const socket of authenticated) pingClient(contexts, socket);
}

export function sendError(socket, code, error, id) {
  send(socket, { type: 'error', ...(id !== undefined ? { id } : {}), code, ...(error ? { error } : {}) });
}

export function send(socket, message) {
  if (socket.readyState === WebSocket.OPEN) socket.send(JSON.stringify(message));
}

function sendState(context, id, state) {
  if (!context.permissions.includes('read')) return sendError(context.socket, 'forbidden', 'Este token não tem permissão de leitura.', id);
  send(context.socket, { type: 'state', ...(id !== undefined ? { id } : {}), state });
}

function handleFunction(context, message, contexts, options) {
  const id = message.id;
  const name = typeof message.name === 'string' ? message.name : '';
  const permission = permissionForFunction(name);
  if (!permission) return sendResult(context.socket, id, { ok: false, error: `Função desconhecida: ${name}` });
  if (!context.permissions.includes(permission)) {
    return sendResult(context.socket, id, { ok: false, code: 'forbidden', error: `Este token não tem permissão para ${name}.` });
  }
  const params = normalizeParams(message.params, context.socket, id);
  if (params) executeFunction(context, message, contexts, options, name, params);
}

function executeFunction(context, message, contexts, options, name, params) {
  const result = runFunction({
    state: options.state,
    options,
    items: context.items,
    emit: (event, data) => emitEvent(contexts, event, data),
  }, name, params);
  sendResult(context.socket, message.id, result);
}

function normalizeParams(value, socket, id) {
  if (value === undefined) return {};
  if (!value || typeof value !== 'object' || Array.isArray(value)) {
    sendError(socket, 'invalid_params', 'params precisa ser um objeto.', id);
    return null;
  }
  const valid = Object.values(value).every((item) => ['string', 'number', 'boolean'].includes(typeof item));
  if (!valid) sendError(socket, 'invalid_params', 'params aceita apenas texto, número e booleano.', id);
  return valid ? value : null;
}

function sendResult(socket, id, result) {
  send(socket, { type: 'result', ...(id !== undefined ? { id } : {}), ...result });
}

function updateTallies(state) {
  const live = new Set([state.program?.id, ...state.overlays.map((item) => item?.id)]);
  for (const input of state.inputs) {
    input.state = live.has(input.id) ? 'program' : state.preview?.id === input.id ? 'preview' : 'off';
  }
}

function pingClient(contexts, socket) {
  const context = contexts.get(socket);
  if (!context || socket.readyState !== WebSocket.OPEN) return;
  if (!context.alive) { socket.terminate(); return; }
  context.alive = false;
  socket.ping();
}
