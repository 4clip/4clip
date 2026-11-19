import { createHymnalState, hymnChanged, lookupHymn, searchCatalog } from './state.mjs';

export const HYMN_FUNCTIONS = new Set([
  'hymnnext', 'hymnprevious', 'hymnfirst', 'hymnstanza', 'hymnhide', 'hymnshow', 'hymntoggle',
  'hymnopen', 'hymnqueueadd', 'hymnqueuenext', 'hymnqueueprevious', 'hymnqueueremove', 'hymnqueuemove', 'hymnsearch',
]);

export function runHymnFunction(context, name, params) {
  const action = name.toLowerCase();
  if (context.options.noHymnal || !context.state.hymnal) {
    return { ok: false, code: 'not_available', error: 'O plugin Meu Hinário está desativado (Configurações › Plugins).' };
  }
  if (action === 'hymnsearch') return searchHymns(params);
  if (action === 'hymnnext') return moveStanza(context, 1);
  if (action === 'hymnprevious') return moveStanza(context, -1);
  if (action === 'hymnfirst') return context.state.hymnal.number === null
    ? failure('Nada a fazer.')
    : setPresentation(context, { number: context.state.hymnal.number, stanza: 1, chorus: false, hidden: false });
  if (action === 'hymnstanza') return setStanza(context, params.value);
  if (action === 'hymnhide' || action === 'hymnshow' || action === 'hymntoggle') return setHidden(context, action);
  if (action === 'hymnopen') return openHymn(context, params.number, params.hymnal);
  if (action === 'hymnqueueadd') return addToQueue(context, params.number, params.hymnal);
  if (action === 'hymnqueuenext') return moveQueue(context, 1);
  if (action === 'hymnqueueprevious') return moveQueue(context, -1);
  if (action === 'hymnqueueremove') return removeFromQueue(context, params.index);
  if (action === 'hymnqueuemove') return moveQueueItem(context, params.from, params.to);
  return failure(`Função de Hinário desconhecida: ${name}`);
}

export function advanceHymnal(state) {
  const current = state.hymnal;
  if (!current) return;
  if (current.chorus) setCurrentHymn(state, { stanza: current.stanza + 1 });
  else if (current.stanza >= current.stanzas) setCurrentHymn(state, { stanza: 1 });
  else if (current.stanza === 2) setCurrentHymn(state, { stanza: current.stanza, chorus: true });
  else setCurrentHymn(state, { stanza: current.stanza + 1 });
}

function setCurrentHymn(state, options) {
  const number = state.hymnal.number ?? 15;
  state.hymnal = createHymnalState({ ...options, number, queue: markCurrent(state.hymnal.queue, number) });
}

function moveStanza(context, direction) {
  const current = context.state.hymnal;
  if (current.hidden) return setPresentation(context, { number: current.number, stanza: current.stanza, chorus: current.chorus, hidden: false });
  if (direction > 0 && current.stanza >= current.stanzas) return failure('Nada a fazer.');
  if (direction < 0 && current.stanza <= 1 && !current.chorus) return failure('Nada a fazer.');
  const enteringChorus = direction > 0 && !current.chorus && current.stanza === 2;
  const stanza = current.chorus ? (direction > 0 ? current.stanza + 1 : current.stanza) : enteringChorus ? current.stanza : current.stanza + direction;
  return setPresentation(context, { number: current.number, stanza, chorus: enteringChorus, hidden: false });
}

function setStanza(context, value) {
  const current = context.state.hymnal;
  if (value === 'chorus') return setPresentation(context, { number: current.number, stanza: current.stanza, chorus: true, hidden: false });
  const stanza = Number(value);
  if (!Number.isInteger(stanza) || stanza < 1 || stanza > current.stanzas) return failure('Estrofe não encontrada.');
  return setPresentation(context, { number: current.number, stanza, chorus: false, hidden: false });
}

function setHidden(context, action) {
  const current = context.state.hymnal;
  const hidden = action === 'hymntoggle' ? !current.hidden : action === 'hymnhide';
  return setPresentation(context, { number: current.number, stanza: current.stanza, chorus: current.chorus, hidden });
}

function openHymn(context, value, hymnal) {
  const number = Number(value);
  if (!lookupHymn(number, hymnal)) return failure(`Hino ${value} não encontrado no Meu Hinário deste computador.`);
  const queue = markCurrent(appendQueue(context.state.hymnal.queue, number), number);
  return setPresentation(context, { number, stanza: 1, chorus: false, hidden: false, queue });
}

function addToQueue(context, value, hymnal) {
  const number = Number(value);
  if (!lookupHymn(number, hymnal)) return failure(`Hino ${value} não encontrado no Meu Hinário deste computador.`);
  const current = context.state.hymnal;
  const queue = current.queue.some((item) => item.number === number)
    ? current.queue
    : [...current.queue, queueItem(number)];
  context.state.hymnal = { ...current, queue };
  emitHymnal(context);
  return success();
}

function moveQueue(context, direction) {
  const current = context.state.hymnal;
  const index = current.queue.findIndex((item) => item.current);
  const next = index + direction;
  const item = current.queue[next];
  if (!item || item.number === null) return failure('Não há outro hino na fila.');
  return setPresentation(context, { number: item.number, stanza: 1, chorus: false, hidden: false, queue: markCurrent(current.queue, item.number) });
}

function searchHymns(params) {
  if (typeof params.query !== 'string' || !params.query.trim()) return failure('Esta função precisa do parâmetro query.');
  const limit = params.limit ?? 20;
  if (!Number.isInteger(limit) || limit < 1) return failure('O parâmetro limit tem que ser um número inteiro a partir de 1.');
  return { ok: true, results: searchCatalog(params.query, params.hymnal, Math.min(limit, 50)) };
}

function removeFromQueue(context, value) {
  if (!isPosition(value)) return failure('O parâmetro index tem que ser uma posição da fila: um número inteiro a partir de 0.');
  const queue = context.state.hymnal.queue;
  if (value >= queue.length) return failure(queuePositionError(value, queue.length));
  if (queue[value].current) return failure(`Não foi possível tirar da fila a posição ${value}: ela não existe ou é o hino aberto.`);
  context.state.hymnal = { ...context.state.hymnal, queue: queue.filter((_, index) => index !== value) };
  emitHymnal(context);
  return success();
}

function moveQueueItem(context, from, to) {
  if (!isPosition(from)) return failure('O parâmetro from tem que ser uma posição da fila: um número inteiro a partir de 0.');
  if (!isPosition(to)) return failure('O parâmetro to tem que ser uma posição da fila: um número inteiro a partir de 0.');
  const queue = context.state.hymnal.queue;
  if (from >= queue.length || to >= queue.length) {
    return failure(`Não foi possível mover o hino da posição ${from} para a ${to}: uma das duas não existe na fila.`);
  }
  if (from === to) return success();
  const reordered = queue.map((item) => ({ ...item }));
  const [item] = reordered.splice(from, 1);
  reordered.splice(to, 0, item);
  context.state.hymnal = { ...context.state.hymnal, queue: reordered };
  emitHymnal(context);
  return success();
}

function isPosition(value) {
  return Number.isInteger(value) && value >= 0;
}

function queuePositionError(position, length) {
  if (length === 0) return `A posição ${position} não existe: a fila do Hinário está vazia.`;
  const count = `${length} ${length === 1 ? 'hino' : 'hinos'}`;
  return `A posição ${position} não existe: a fila do Hinário tem ${count} (posições 0 a ${length - 1}).`;
}

function setPresentation(context, options) {
  context.state.hymnal = createHymnalState({ ...options, queue: options.queue ?? context.state.hymnal.queue });
  emitHymnal(context);
  return success();
}

function emitHymnal(context) {
  context.emit('hymnal', { hymnal: context.state.hymnal });
  const changed = hymnChanged(context.state.hymnal);
  if (changed) context.emit('hymn.changed', changed);
}

function appendQueue(queue, number) {
  return queue.some((item) => item.number === number) ? queue : [...queue, queueItem(number)];
}

function queueItem(number) {
  const hymn = lookupHymn(number);
  return { hymnal: hymn?.hymnal ?? null, number, title: hymn?.title ?? null, current: false };
}

function markCurrent(queue, number) {
  return queue.map((item) => ({ ...item, current: item.number === number }));
}

function success() { return { ok: true }; }
function failure(error) { return { ok: false, error }; }
