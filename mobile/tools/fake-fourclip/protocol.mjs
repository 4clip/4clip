import { Buffer } from 'node:buffer';
import { hymnChanged, COMPUTER_NAME, PROJECT_NAME } from './state.mjs';
import { cutPreview, emitEvent, handleAuthenticated, pingClients, send, sendError, setStreaming } from './messages.mjs';
import { advanceHymnal } from './hymnal.mjs';

const MAX_PENDING = 8;
const MAX_AUTHENTICATED = 32;
const MAX_PENDING_BYTES = 4 * 1024;
const MAX_MESSAGE_BYTES = 64 * 1024;
const PAIRING_WINDOW_MS = 5 * 60 * 1000;
const PAIRING_ATTEMPT_WINDOW_MS = 60 * 1000;
const PAIRING_LIMIT = 5;
const PAIRING_ERRORS_PER_SOCKET = 3;

export function createFourclipProtocol(wss, options) {
  const contexts = new Map();
  const waiting = new Set();
  const authenticated = new Set();
  initializeOptions(options, authenticated);
  wss.on('connection', (socket) => addConnection(socket, contexts, waiting, options));
  const timers = startProtocolTimers(contexts, authenticated, options);

  return {
    contexts,
    authenticated,
    ...timers,
    emit: (event, data) => emitEvent(contexts, event, data),
    setStreaming: (active) => setStreaming(options.state, contexts, active),
    cut: () => cutPreview(options.state, contexts),
    setProject: (project) => {
      options.state.project = project;
      emitEvent(contexts, 'project', { project });
    },
    drop: () => { for (const socket of wss.clients) socket.terminate(); },
    closeAll: (code) => { for (const socket of authenticated) socket.close(code, 'console command'); },
    revoke: () => revoke(options.tokens, authenticated),
    stop: timers.stop,
  };
}

function initializeOptions(options, authenticated) {
  options.authenticated = authenticated;
  options.globalAttempts = [];
  options.pairExpiresAt = Date.now() + PAIRING_WINDOW_MS;
  options.pairConsumed = false;
}

function startProtocolTimers(contexts, authenticated, options) {
  const hymnTimer = setInterval(() => {
    if (!options.state.hymnal) return;
    advanceHymnal(options.state);
    emitHymnal(contexts, options.state.hymnal);
  }, 20_000);
  const keepAliveTimer = setInterval(() => pingClients(contexts, authenticated), 15_000);
  hymnTimer.unref();
  keepAliveTimer.unref();
  return {
    hymnTimer,
    keepAliveTimer,
    stop: () => { clearInterval(hymnTimer); clearInterval(keepAliveTimer); },
  };
}

function addConnection(socket, contexts, waiting, options) {
  const context = { socket, authenticated: false, permissions: [], pairErrors: 0, items: new Map(), timer: null, alive: true };
  contexts.set(socket, context);
  waiting.add(socket);
  context.timer = setTimeout(() => socket.close(4001, 'hello deadline exceeded'), 5_000);
  context.timer.unref();
  if (waiting.size > MAX_PENDING) {
    const oldest = waiting.values().next().value;
    waiting.delete(oldest);
    oldest?.close(4001, 'too many pending clients');
  }
  socket.on('message', (data, isBinary) => handleMessage(context, data, isBinary, contexts, waiting, options));
  socket.on('pong', () => { context.alive = true; });
  socket.on('close', () => removeConnection(context, contexts, waiting, options));
  socket.on('error', () => undefined);
}

function handleMessage(context, data, isBinary, contexts, waiting, options) {
  const size = Buffer.byteLength(data);
  if (size > (context.authenticated ? MAX_MESSAGE_BYTES : MAX_PENDING_BYTES)) {
    context.socket.close(1009, 'message too large');
    return;
  }
  if (isBinary) return sendError(context.socket, 'binary_not_supported', 'Envie mensagens em texto.');
  const message = parseMessage(data, context.socket);
  if (!message) return;
  if (!context.authenticated) return authenticate(context, message, contexts, waiting, options);
  handleAuthenticated(context, message, contexts, options);
}

function parseMessage(data, socket) {
  try {
    const value = JSON.parse(data.toString());
    if (value && typeof value === 'object' && !Array.isArray(value)) return value;
  } catch {
    sendError(socket, 'invalid_json', 'Mensagem não é um objeto JSON válido.');
    return null;
  }
  sendError(socket, 'invalid_json', 'Mensagem não é um objeto JSON válido.');
  return null;
}

function authenticate(context, message, contexts, waiting, options) {
  if (message.type === 'hello') return authenticateHello(context, message, contexts, waiting, options);
  if (message.type === 'pair') return authenticatePair(context, message, contexts, waiting, options);
  context.socket.close(4001, 'hello or pair required');
}

function authenticateHello(context, message, contexts, waiting, options) {
  const tokenInfo = options.tokens.get(message.token);
  if (!tokenInfo) return context.socket.close(4001, 'invalid token');
  if (!admitClient(context, contexts, waiting)) return;
  becomeAuthenticated(context, tokenInfo.permissions, contexts, waiting, options);
  send(context.socket, {
    type: 'hello', ok: true, server: '4clip', protocol: 1,
    permissions: context.permissions,
    ...(context.permissions.includes('read') ? {
      project: options.state.project ?? PROJECT_NAME,
      host: options.state.host ?? COMPUTER_NAME,
      httpPort: options.httpPort ?? null,
      wsPort: options.wsPort ?? null,
    } : {}),
  });
  sendCurrentHymn(context, options);
}

function authenticatePair(context, message, contexts, waiting, options) {
  const now = Date.now();
  options.globalAttempts = options.globalAttempts.filter((time) => time > now - PAIRING_ATTEMPT_WINDOW_MS);
  const globalAttempts = options.globalAttempts;
  if (globalAttempts.length >= PAIRING_LIMIT) return pairingError(context, message.id, 'too_many_attempts', contexts, waiting, options);
  const code = String(message.code ?? '').replace(/\s/g, '');
  const noCode = pairUnavailable(options.pairCode, options.pairExpiresAt, options.pairConsumed);
  if (noCode && noCode !== 'code_expired') return pairingError(context, message.id, 'invalid_code');
  const codeExpired = Date.now() > options.pairExpiresAt;
  if (codeExpired || code !== options.pairCode || options.pairConsumed) {
    globalAttempts.push(Date.now());
    return pairingError(context, message.id, codeExpired && code === options.pairCode ? 'code_expired' : 'invalid_code');
  }
  if (options.pairingFails) return pairingError(context, message.id, 'pairing_failed');
  options.pairConsumed = true;
  const token = options.makeToken();
  const permissions = ['read', 'inputs', 'audio'];
  options.tokens.set(token, { permissions, client: String(message.client ?? 'App mobile') });
  send(context.socket, { type: 'paired', id: message.id, token, permissions });
}

function pairUnavailable(code, expiresAt, consumed) {
  if (!code || consumed) return 'invalid_code';
  return Date.now() > expiresAt ? 'code_expired' : null;
}

function pairingError(context, id, code) {
  context.pairErrors += 1;
  send(context.socket, { type: 'error', ...(id !== undefined ? { id } : {}), code });
  if (context.pairErrors >= PAIRING_ERRORS_PER_SOCKET) context.socket.close(4001, 'too many pairing errors');
}

function admitClient(context, contexts, waiting) {
  const count = [...contexts.values()].filter((item) => item.authenticated).length;
  if (count >= MAX_AUTHENTICATED) {
    context.socket.close(4003, 'client limit reached');
    return false;
  }
  return true;
}

function becomeAuthenticated(context, permissions, contexts, waiting, options) {
  clearTimeout(context.timer);
  context.timer = null;
  waiting.delete(context.socket);
  context.authenticated = true;
  context.permissions = [...permissions];
  options.authenticated.add(context.socket);
}

function sendCurrentHymn(context, options) {
  if (!context.permissions.includes('read') || !options.state.hymnal) return;
  const data = hymnChanged(options.state.hymnal);
  if (data) send(context.socket, { type: 'event', event: 'hymn.changed', data });
}

function emitHymnal(contexts, hymnal) {
  emitEvent(contexts, 'hymnal', { hymnal });
  const data = hymnChanged(hymnal);
  if (data) emitEvent(contexts, 'hymn.changed', data);
}

function revoke(tokens, authenticated) {
  tokens.clear();
  for (const socket of authenticated) socket.close(4001, 'token revoked');
}

function removeConnection(context, contexts, waiting, options) {
  clearTimeout(context.timer);
  waiting.delete(context.socket);
  options.authenticated.delete(context.socket);
  contexts.delete(context.socket);
}

