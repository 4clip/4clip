import { createServer } from 'node:http';
import { networkInterfaces } from 'node:os';
import { randomBytes } from 'node:crypto';
import { resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { createInterface } from 'node:readline';
import { WebSocketServer } from 'ws';
import { createFourclipProtocol } from './protocol.mjs';
import { createInitialState, COMPUTER_NAME } from './state.mjs';
import { createSnapshotHandlerState, handleSnapshot } from './snapshot.mjs';

export async function startFakeFourclip(config = parseArguments(process.argv.slice(2))) {
  const state = createInitialState();
  const tokens = createTokens(config);
  if (config.noHymnal) delete state.hymnal;
  const options = { ...config, state, tokens, makeToken, pairingFails: config.pairingFails };
  const httpServer = createHttpServer(tokens, state, config);
  const webSocketServer = new WebSocketServer({ host: '0.0.0.0', port: config.port, maxPayload: 64 * 1024 });
  const protocol = createFourclipProtocol(webSocketServer, options);
  await Promise.all([waitForListen(webSocketServer), waitForListen(httpServer, config.httpPort)]);
  const ports = { websocket: webSocketServer.address().port, http: httpServer.address().port };
  state.wsPort = ports.websocket;
  state.httpPort = ports.http;
  options.wsPort = ports.websocket;
  options.httpPort = ports.http;
  printStartup(config, ports, tokens);
  const controls = attachConsole(protocol, state);
  return createRuntime({ httpServer, webSocketServer, protocol, controls });
}

function parseArguments(args) {
  const values = new Map();
  for (let index = 0; index < args.length; index += 1) {
    if (args[index].startsWith('--')) values.set(args[index].slice(2), args[index + 1] ?? '');
  }
  const port = parsePort(values.get('port') ?? '4600', 'port');
  const httpPort = parsePort(values.get('http-port') ?? '4601', 'http-port');
  const pairCode = (values.get('pair-code') ?? createPairCode()).replace(/\s/g, '');
  if (!/^\d{6}$/.test(pairCode)) throw new Error('--pair-code precisa ter seis dígitos.');
  return {
    port,
    httpPort,
    pairCode,
    advertiseHost: values.get('host'),
    principalToken: values.get('token') || makeToken(),
    readOnlyToken: values.get('read-only-token') || makeToken(),
    pairingFails: args.includes('--pairing-fails'),
    noHymnal: args.includes('--no-hymnal'),
    noSnapshots: args.includes('--no-snapshots'),
    snapshotDir: values.get('snapshot-dir'),
  };
}

function parsePort(value, label) {
  const port = Number(value);
  if (!Number.isInteger(port) || port < 0 || port > 65535) throw new Error(`--${label} precisa estar entre 0 e 65535.`);
  return port;
}

function createTokens(config) {
  return new Map([
    [config.principalToken, { permissions: ['read', 'inputs', 'broadcast', 'audio'], client: 'Operador principal' }],
    [config.readOnlyToken, { permissions: ['read'], client: 'Leitura' }],
  ]);
}

function createHttpServer(tokens, state, config) {
  const snapshotState = createSnapshotHandlerState();
  return createServer((request, response) => {
    if (handleSnapshot(request, response, tokens, state, config, snapshotState)) return;
    response.writeHead(404, { 'Content-Type': 'application/json; charset=utf-8' });
    response.end(JSON.stringify({ ok: false, error: 'Endereço não encontrado.' }));
  });
}

function waitForListen(server, port) {
  return new Promise((resolveListen, rejectListen) => {
    server.once('error', rejectListen);
    server.once('listening', resolveListen);
    if (port !== undefined) server.listen(port, '0.0.0.0');
  });
}

function printStartup(config, ports, tokens) {
  const addresses = getNetworkAddresses();
  const host = config.advertiseHost || addresses[0] || '127.0.0.1';
  const link = `fourclip://pair?host=${encodeURIComponent(host)}&port=${ports.websocket}&code=${config.pairCode}&name=${encodeURIComponent(COMPUTER_NAME)}&http=${ports.http}`;
  console.log('4clip falso pronto para desenvolvimento.');
  console.log(`Endereços da máquina: ${addresses.join(', ') || '127.0.0.1'}`);
  console.log(`WebSocket: ws://${host}:${ports.websocket}`);
  console.log(`HTTP: http://${host}:${ports.http}`);
  console.log(`Porta WebSocket: ${ports.websocket}`);
  console.log(`Porta HTTP: ${ports.http}`);
  console.log(`Token principal: ${config.principalToken}`);
  console.log(`Token somente leitura: ${config.readOnlyToken}`);
  console.log(`Código de pareamento: ${config.pairCode}`);
  console.log(`Link de pareamento: ${link}`);
  console.log('Comandos: cut, drop, close 4001, revoke, stream on|off, project <nome>');
  if (!tokens.size) console.warn('Nenhum token de acesso foi cadastrado.');
}

function getNetworkAddresses() {
  const addresses = Object.values(networkInterfaces()).flatMap((entries) => entries ?? [])
    .filter((entry) => (entry.family === 'IPv4' || entry.family === 4) && !entry.internal && !entry.address.startsWith('169.254.'))
    .map((entry) => entry.address);
  return [...new Set(addresses)];
}

function createPairCode() {
  return String(randomBytes(4).readUInt32BE() % 1_000_000).padStart(6, '0');
}

function makeToken() {
  return `stk_${randomBytes(32).toString('base64url')}`;
}

function attachConsole(protocol, state) {
  const readline = createInterface({ input: process.stdin, crlfDelay: Infinity });
  readline.on('line', (line) => runCommand(line, protocol, state));
  return readline;
}

function runCommand(line, protocol, state) {
  const [command, argument] = line.trim().split(/\s+/);
  const simpleCommands = {
    cut: () => simulateCut(protocol, state),
    drop: () => logCommand(() => protocol.drop(), 'Conexões derrubadas.'),
    revoke: () => logCommand(() => protocol.revoke(), 'Tokens revogados.'),
  };
  if (simpleCommands[command]) return simpleCommands[command]();
  if (command === 'project') {
    const name = line.trim().slice('project'.length).trim();
    if (name) protocol.setProject(name);
    return;
  }
  if (command === 'stream') return runStreamCommand(protocol, argument);
  if (command === 'close') return runCloseCommand(protocol, argument);
  if (command === 'help') console.log('Comandos: cut, drop, close 4001, revoke, stream on|off, project <nome>');
  else if (command) console.log('Comando desconhecido. Digite help para ver as opções.');
}

function simulateCut(protocol, state) {
  protocol.cut();
  console.log(`Corte simulado. Program ${state.program?.id ?? 'vazio'}, preview ${state.preview?.id ?? 'vazio'}.`);
}

function runStreamCommand(protocol, argument) {
  if (!['on', 'off'].includes(argument)) return console.log('Use stream on ou stream off.');
  protocol.setStreaming(argument === 'on');
  console.log(`Transmissão ${argument === 'on' ? 'ligada' : 'desligada'}.`);
}

function runCloseCommand(protocol, argument) {
  const code = Number(argument);
  if (!Number.isInteger(code) || ![1001, 1009, 4000, 4001, 4003].includes(code)) {
    return console.log('Informe um código válido: 1001, 1009, 4000, 4001 ou 4003.');
  }
  protocol.closeAll(code);
  console.log(`Clientes fechados com ${code}.`);
}

function logCommand(run, message) {
  run();
  console.log(message);
}

function createRuntime({ httpServer, webSocketServer, protocol, controls }) {
  let stopping = false;
  return {
    async stop() {
      if (stopping) return;
      stopping = true;
      controls.close();
      process.stdin.pause();
      protocol.stop();
      for (const socket of webSocketServer.clients) socket.terminate();
      await Promise.all([
        closeServer(webSocketServer),
        closeServer(httpServer),
      ]);
    },
  };
}

function closeServer(server) {
  return new Promise((resolveClose) => server.close(() => resolveClose()));
}

async function main() {
  const runtime = await startFakeFourclip();
  const stop = () => { void runtime.stop().then(() => process.exit(0)); };
  process.once('SIGINT', stop);
  process.once('SIGTERM', stop);
}

const entryFile = process.argv[1] ? resolve(process.argv[1]) : '';
if (entryFile === fileURLToPath(import.meta.url)) {
  main().catch((error) => {
    console.error(`Não foi possível iniciar o 4clip falso: ${error.message}`);
    process.exitCode = 1;
  });
}
