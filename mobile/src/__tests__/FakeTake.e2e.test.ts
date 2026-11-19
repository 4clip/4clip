import { spawn, type ChildProcessWithoutNullStreams } from 'node:child_process';
import { get as httpGet } from 'node:http';
import { resolve } from 'node:path';
import WebSocket from 'ws';
import { HttpSnapshotSource, type SnapshotResponse } from '../api/HttpSnapshotSource';
import { TakeClient, type TakeClientStorage, type TakeSocket } from '../api/TakeClient';
import type { TakeTarget } from '../api/protocol';

jest.setTimeout(20_000);

const serverPath = resolve(__dirname, '../../tools/fake-take/server.mjs');
let fakeProcess: ChildProcessWithoutNullStreams;
let output = '';
let errorOutput = '';
let webSocketPort = 0;
let httpPort = 0;
let pairCode = '';
let principalToken = '';
let readOnlyToken = '';
let socketCreations = 0;
const clients = new Set<TakeClient>();

beforeAll(async () => {
  fakeProcess = spawn(process.execPath, [
    ...process.execArgv,
    serverPath,
    '--port', '0',
    '--http-port', '0',
    '--pair-code', '381247',
  ], { cwd: resolve(__dirname, '../..'), stdio: 'pipe' });
  fakeProcess.stdout.on('data', (chunk: Buffer) => { output += chunk.toString(); });
  fakeProcess.stderr.on('data', (chunk: Buffer) => { errorOutput += chunk.toString(); });
  await waitForOutput('Link de pareamento:');
  webSocketPort = readNumber('Porta WebSocket');
  httpPort = readNumber('Porta HTTP');
  pairCode = readValue('Código de pareamento');
  principalToken = readValue('Token principal');
  readOnlyToken = readValue('Token somente leitura');
});

afterEach(() => {
  for (const client of clients) client.disconnect();
  clients.clear();
});

afterAll(async () => {
  if (!fakeProcess || fakeProcess.exitCode !== null) return;
  await new Promise<void>((resolveExit) => {
    const timeout = setTimeout(() => resolveExit(), 5_000);
    fakeProcess.once('exit', () => {
      clearTimeout(timeout);
      resolveExit();
    });
    fakeProcess.kill('SIGTERM');
  });
  if (fakeProcess.exitCode === null) fakeProcess.kill('SIGKILL');
});

describe('Fake Take com o TakeClient real', () => {
  it('pareia, salva o token, recebe state e executa PreviewInput e Cut pelos eventos', async () => {
    const savedTokens: string[] = [];
    const storage = makeStorage({ savedTokens });
    const client = createClient(storage);
    const target = makeTarget({ pairingCode: pairCode });
    await client.connect(target);
    await waitFor(() => client.getStatus() === 'connected' && client.getCurrentState().inputs.length === 8);

    expect(savedTokens).toHaveLength(1);
    expect(client.getCurrentState().projectName).toBe('Evento de domingo');
    expect(client.getCurrentState().hymn?.hymnal).toBe('Harpa Cristã');
    expect(client.getCurrentState().preview?.id).toBe(3);

    await expect(client.call('PreviewInput', { input: 'id:4' })).resolves.toMatchObject({ ok: true });
    expect(client.getCurrentState().preview?.id).toBe(4);
    await expect(client.call('Cut')).resolves.toMatchObject({ ok: true });
    expect(client.getCurrentState().program?.id).toBe(4);
    expect(client.getCurrentState().preview?.id).toBe(1);
    await expect(client.call('OverlayInput1In', { input: 'id:6' })).resolves.toMatchObject({ ok: true });
    expect(client.getCurrentState().overlays[0]?.id).toBe(6);
    await expect(client.call('FadeToBlack')).resolves.toMatchObject({ ok: true });
    expect(client.getCurrentState().ftb).toBe(true);
    await expect(client.call('SetTransitionDuration1', { value: 750 })).resolves.toMatchObject({ ok: true });
    expect(client.getCurrentState().transitions[0].durationMs).toBe(750);
    await expect(client.call('SetVolume', { input: 2, value: 40 })).resolves.toMatchObject({ ok: true });
    expect(client.getCurrentState().audio.channels[1].volume).toBe(40);

    const snapshots = new HttpSnapshotSource({ fetcher: fetchSnapshot });
    await expect(snapshots.connect({ host: '127.0.0.1', httpPort, token: savedTokens[0] })).resolves.toBe(true);
    snapshots.disconnect();
  });

  it('recusa uma função sem a permissão correspondente', async () => {
    const client = createClient(makeStorage());
    await client.connect(makeTarget({ token: readOnlyToken }));
    await waitFor(() => client.getStatus() === 'connected' && client.getCurrentState().inputs.length === 8);
    await expect(client.call('PreviewInput', { input: 'id:4' })).resolves.toMatchObject({ ok: false, code: 'forbidden' });
  });

  it('reconecta e atualiza o estado; fechamento 4001 apaga o token salvo', async () => {
    const storage = makeStorage({ token: principalToken });
    const client = createClient(storage);
    await client.connect(makeTarget({}));
    await waitFor(() => client.getStatus() === 'connected' && client.getCurrentState().inputs.length === 8);
    const previousProgram = client.getCurrentState().program?.id;
    const nextProgram = client.getCurrentState().inputs.find((input) => input.id !== previousProgram)?.id;
    expect(previousProgram).toBeDefined();
    expect(nextProgram).toBeDefined();
    await client.call('PreviewInput', { input: `id:${nextProgram}` });
    await client.call('Cut');
    expect(client.getCurrentState().program?.id).toBe(nextProgram);

    const beforeReconnect = socketCreations;
    fakeProcess.stdin.write('drop\ncut\n');
    await waitForOutput(`Corte simulado. Program ${previousProgram}, preview ${nextProgram}.`);
    await waitFor(() => client.getStatus() === 'connected' && client.getCurrentState().program?.id === previousProgram, 'estado atualizado após reconectar');
    expect(socketCreations).toBeGreaterThan(beforeReconnect);

    fakeProcess.stdin.write('revoke\n');
    await waitForOutput('Tokens revogados.');
    await waitFor(() => (storage.clearToken as jest.Mock).mock.calls.length > 0);
    expect(storage.clearToken).toHaveBeenCalledWith('127.0.0.1', webSocketPort);
  });
});

function createClient(storage: TakeClientStorage): TakeClient {
  const client = new TakeClient({
    createSocket: (url) => {
      socketCreations += 1;
      return new WebSocket(url) as unknown as TakeSocket;
    },
    storage,
    clientName: 'Teste ponta a ponta',
  });
  clients.add(client);
  return client;
}

function makeStorage(options: { savedTokens?: string[]; token?: string } = {}): TakeClientStorage {
  return {
    getToken: jest.fn().mockResolvedValue(options.token ?? null),
    saveToken: jest.fn(async (_host, _port, token) => { options.savedTokens?.push(token); }),
    clearToken: jest.fn().mockResolvedValue(undefined),
  };
}

function makeTarget(extra: Partial<TakeTarget>): TakeTarget {
  return { host: '127.0.0.1', port: webSocketPort, httpPort, ...extra };
}

async function waitForOutput(text: string): Promise<void> {
  await waitFor(() => output.includes(text), `servidor imprimir ${text}`, 10_000);
}

async function waitFor(predicate: () => boolean, description = 'condição', timeout = 6_000): Promise<void> {
  const deadline = Date.now() + timeout;
  while (Date.now() < deadline) {
    if (predicate()) return;
    if (fakeProcess?.exitCode !== null && fakeProcess?.exitCode !== undefined) {
      throw new Error(`Take falso encerrou antes de ${description}: ${errorOutput}\n${output}`);
    }
    await delay(15);
  }
  throw new Error(`Tempo esgotado aguardando ${description}: ${errorOutput}\n${output}`);
}

function readNumber(label: string): number {
  return Number(readValue(label));
}

function readValue(label: string): string {
  const line = output.split(/\r?\n/).find((item) => item.startsWith(`${label}: `));
  if (!line) throw new Error(`O Take falso não imprimiu ${label}: ${output}`);
  return line.slice(label.length + 2).trim();
}

function fetchSnapshot(url: string, init: { headers: Record<string, string> }): Promise<SnapshotResponse> {
  return new Promise((resolveResponse, rejectResponse) => {
    const request = httpGet(url, { headers: init.headers }, (response) => {
      const headers = response.headers;
      response.resume();
      resolveResponse({
        status: response.statusCode ?? 0,
        headers: { get: (name) => {
          const value = headers[name.toLowerCase()];
          return Array.isArray(value) ? value.join(', ') : value ?? null;
        } },
        blob: async () => new Blob(),
      });
    });
    request.on('error', rejectResponse);
  });
}

function delay(milliseconds: number): Promise<void> {
  return new Promise((resolveDelay) => setTimeout(resolveDelay, milliseconds));
}
