import { spawn, type ChildProcessWithoutNullStreams } from 'node:child_process';
import { get as httpGet } from 'node:http';
import { resolve } from 'node:path';
import WebSocket from 'ws';
import { HttpSnapshotSource, type SnapshotResponse } from '../api/HttpSnapshotSource';
import { FourclipClient, type FourclipClientStorage, type FourclipSocket } from '../api/FourclipClient';
import type { FourclipTarget } from '../api/protocol';

jest.setTimeout(20_000);

const serverPath = resolve(__dirname, '../../tools/fake-fourclip/server.mjs');
let fakeProcess: ChildProcessWithoutNullStreams;
let output = '';
let errorOutput = '';
let webSocketPort = 0;
let httpPort = 0;
let pairCode = '';
let principalToken = '';
let readOnlyToken = '';
let socketCreations = 0;
const clients = new Set<FourclipClient>();
const extraProcesses = new Set<ChildProcessWithoutNullStreams>();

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
  await Promise.all([...extraProcesses].map(stopFakeProcess));
  if (!fakeProcess || fakeProcess.exitCode !== null) return;
  await stopFakeProcess(fakeProcess);
});

describe('Fake 4clip com o FourclipClient real', () => {
  it('pareia, salva o token, recebe state e executa PreviewInput e Cut pelos eventos', async () => {
    const savedTokens: string[] = [];
    const storage = makeStorage({ savedTokens });
    const client = createClient(storage);
    const target = makeTarget({ pairingCode: pairCode });
    await client.connect(target);
    await waitFor(() => client.getStatus() === 'connected' && client.getCurrentState().inputs.length === 8);

    expect(savedTokens).toHaveLength(1);
    expect(client.getCurrentState()).toMatchObject({ project: 'Evento de domingo', host: '4clip de demonstração', httpPort, wsPort: webSocketPort });
    expect(client.getCurrentState().hymnal?.lines).toContain('Longe, longe do meu Salvador.');
    expect(client.getCurrentState().hymn?.lines).toContain('Longe, longe do meu Salvador.');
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

    await expect(client.call('HymnStanza', { value: 2 })).resolves.toMatchObject({ ok: true });
    await expect(client.call('HymnNext')).resolves.toMatchObject({ ok: true });
    expect(client.getCurrentState().hymnal?.chorus).toBe(true);
    await expect(client.call('HymnPrevious')).resolves.toMatchObject({ ok: true });
    expect(client.getCurrentState().hymnal).toMatchObject({ stanza: 2, chorus: false });
    await expect(client.call('HymnFirst')).resolves.toMatchObject({ ok: true });
    expect(client.getCurrentState().hymnal?.stanza).toBe(1);
    await expect(client.call('HymnStanza', { value: 'chorus' })).resolves.toMatchObject({ ok: true });
    await expect(client.call('HymnHide')).resolves.toMatchObject({ ok: true });
    expect(client.getCurrentState().hymnal?.hidden).toBe(true);
    await expect(client.call('HymnShow')).resolves.toMatchObject({ ok: true });
    expect(client.getCurrentState().hymnal?.hidden).toBe(false);
    await expect(client.call('HymnQueueAdd', { number: 291 })).resolves.toMatchObject({ ok: true });
    await expect(client.call('HymnQueueNext')).resolves.toMatchObject({ ok: true });
    expect(client.getCurrentState().hymnal?.number).toBe(291);
    await expect(client.call('HymnQueuePrevious')).resolves.toMatchObject({ ok: true });
    expect(client.getCurrentState().hymnal?.number).toBe(15);
    await expect(client.call('HymnOpen', { number: 291 })).resolves.toMatchObject({ ok: true });
    expect(client.getCurrentState().hymnal?.title).toBe('Rocha eterna');
    await expect(client.call('HymnOpen', { number: 999 })).resolves.toMatchObject({ ok: false });

    const snapshotUrls: string[] = [];
    const snapshots = new HttpSnapshotSource({ fetcher: (url, init) => { snapshotUrls.push(url); return fetchSnapshot(url, init) } });
    await expect(snapshots.connect({ host: '127.0.0.1', httpPort, token: savedTokens[0] })).resolves.toBe(true);
    expect(snapshotUrls[0]).toContain('target=program&w=160');
    await delay(1_050);
    await snapshots.getSnapshot('program');
    expect(snapshotUrls[1]).toContain('target=program&w=480');
    snapshots.disconnect();

    fakeProcess.stdin.write('project Evento especial\n');
    await waitFor(() => client.getCurrentState().project === 'Evento especial', 'evento atualizar pelo event project');
    fakeProcess.stdin.write('project Evento de domingo\n');
  });

  it('retorna not_available para funções do Hinário desativado e sem snapshot disponível', async () => {
    const child = await startExtraFakeFourclip(['--no-hymnal', '--no-snapshots']);
    const token = readValueFrom(child.output, 'Token principal');
    const client = createClient(makeStorage({ token }));
    const fourclip = makeTarget({ port: readNumberFrom(child.output, 'Porta WebSocket'), httpPort: readNumberFrom(child.output, 'Porta HTTP'), token });
    await client.connect(fourclip);
    await waitFor(() => client.getStatus() === 'connected' && client.getCurrentState().inputs.length === 8);
    expect(client.getCurrentState().hymnal).toBeNull();
    await expect(client.call('HymnNext')).resolves.toMatchObject({ ok: false, code: 'not_available' });
    await expect(client.call('HymnSearch', { query: 'graca' })).resolves.toMatchObject({ ok: false, code: 'not_available' });
    const snapshots = new HttpSnapshotSource({ fetcher: fetchSnapshot });
    await expect(snapshots.connect({ host: fourclip.host, httpPort: fourclip.httpPort, token })).resolves.toBe(false);
    snapshots.disconnect();
    await stopFakeProcess(child.process);
    extraProcesses.delete(child.process);
  });

  it('recusa uma função sem a permissão correspondente', async () => {
    const client = createClient(makeStorage());
    await client.connect(makeTarget({ token: readOnlyToken }));
    await waitFor(() => client.getStatus() === 'connected' && client.getCurrentState().inputs.length === 8);
    await expect(client.call('HymnSearch', { query: 'graca' })).resolves.toMatchObject({ ok: true, results: [{ number: 12, title: 'Graça Excelsa' }] });
    await expect(client.call('PreviewInput', { input: 'id:4' })).resolves.toMatchObject({ ok: false, code: 'forbidden' });
  });

  it('busca por título ou número e edita a fila com funções do Meu Hinário', async () => {
    const child = await startExtraFakeFourclip([]);
    const token = readValueFrom(child.output, 'Token principal');
    const client = createClient(makeStorage({ token }));
    const fourclip = makeTarget({ port: readNumberFrom(child.output, 'Porta WebSocket'), httpPort: readNumberFrom(child.output, 'Porta HTTP'), token });
    await client.connect(fourclip);
    await waitFor(() => client.getStatus() === 'connected' && client.getCurrentState().inputs.length === 8);

    await expect(client.call('HymnSearch', { query: 'GRACA', limit: 20 })).resolves.toMatchObject({
      ok: true,
      results: [{ hymnal: 'Harpa Cristã', number: 12, title: 'Graça Excelsa' }],
    });
    await expect(client.call('HymnSearch', { query: 'cels' })).resolves.toMatchObject({
      ok: true,
      results: [{ number: 12, title: 'Graça Excelsa' }],
    });
    await expect(client.call('HymnSearch', { query: '12', limit: 2 })).resolves.toMatchObject({
      ok: true,
      results: [{ number: 12 }, { number: 120 }],
    });
    await expect(client.call('HymnSearch', { query: 'inexistente' })).resolves.toMatchObject({ ok: true, results: [] });
    await expect(client.call('HymnSearch', {})).resolves.toMatchObject({ ok: false, error: 'Esta função precisa do parâmetro query.' });
    await expect(client.call('HymnSearch', { query: 'graça', limit: 0 })).resolves.toMatchObject({
      ok: false,
      error: 'O parâmetro limit tem que ser um número inteiro a partir de 1.',
    });

    await expect(client.call('HymnOpen', { number: 12, hymnal: 'Harpa Cristã' })).resolves.toMatchObject({ ok: true });
    expect(client.getCurrentState().hymnal).toMatchObject({ number: 12, title: 'Graça Excelsa' });
    await expect(client.call('HymnQueueAdd', { number: 120, hymnal: 'Harpa Cristã' })).resolves.toMatchObject({ ok: true });
    expect(client.getCurrentState().hymnal?.queue.map((item) => item.number)).toEqual([15, 291, 12, 120]);

    await expect(client.call('HymnQueueMove', { from: 3, to: 1 })).resolves.toMatchObject({ ok: true });
    expect(client.getCurrentState().hymnal?.queue.map((item) => item.number)).toEqual([15, 120, 291, 12]);
    await expect(client.call('HymnQueueRemove', { index: 1 })).resolves.toMatchObject({ ok: true });
    expect(client.getCurrentState().hymnal?.queue.map((item) => item.number)).toEqual([15, 291, 12]);
    await expect(client.call('HymnQueueRemove', { index: 2 })).resolves.toMatchObject({
      ok: false,
      error: 'Não foi possível tirar da fila a posição 2: ela não existe ou é o hino aberto.',
    });
    await expect(client.call('HymnQueueRemove', { index: 9 })).resolves.toMatchObject({
      ok: false,
      error: 'A posição 9 não existe: a fila do Hinário tem 3 hinos (posições 0 a 2).',
    });
    await expect(client.call('HymnQueueMove', { from: 0, to: 9 })).resolves.toMatchObject({
      ok: false,
      error: 'Não foi possível mover o hino da posição 0 para a 9: uma das duas não existe na fila.',
    });
    await expect(client.call('HymnQueueMove', { from: -1, to: 0 })).resolves.toMatchObject({
      ok: false,
      error: 'O parâmetro from tem que ser uma posição da fila: um número inteiro a partir de 0.',
    });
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

function createClient(storage: FourclipClientStorage): FourclipClient {
  const client = new FourclipClient({
    createSocket: (url) => {
      socketCreations += 1;
      return new WebSocket(url) as unknown as FourclipSocket;
    },
    storage,
    clientName: 'Teste ponta a ponta',
  });
  clients.add(client);
  return client;
}

function makeStorage(options: { savedTokens?: string[]; token?: string } = {}): FourclipClientStorage {
  return {
    getToken: jest.fn().mockResolvedValue(options.token ?? null),
    saveToken: jest.fn(async (_host, _port, token) => { options.savedTokens?.push(token); }),
    clearToken: jest.fn().mockResolvedValue(undefined),
  };
}

function makeTarget(extra: Partial<FourclipTarget>): FourclipTarget {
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
      throw new Error(`4clip falso encerrou antes de ${description}: ${errorOutput}\n${output}`);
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
  if (!line) throw new Error(`O 4clip falso não imprimiu ${label}: ${output}`);
  return line.slice(label.length + 2).trim();
}

async function startExtraFakeFourclip(args: string[]): Promise<{ process: ChildProcessWithoutNullStreams; output: string }> {
  const childProcess = spawn(process.execPath, [...process.execArgv, serverPath, '--port', '0', '--http-port', '0', '--pair-code', '173942', ...args], {
    cwd: resolve(__dirname, '../..'), stdio: 'pipe',
  });
  extraProcesses.add(childProcess);
  const child = { process: childProcess, output: '' };
  childProcess.stdout.on('data', (chunk: Buffer) => { child.output += chunk.toString(); });
  childProcess.stderr.on('data', (chunk: Buffer) => { errorOutput += chunk.toString(); });
  await waitFor(() => child.output.includes('Link de pareamento:'), '4clip falso auxiliar iniciar', 10_000);
  return child;
}

function readValueFrom(text: string, label: string): string {
  const line = text.split(/\r?\n/).find((item) => item.startsWith(`${label}: `));
  if (!line) throw new Error(`O 4clip falso não imprimiu ${label}: ${text}`);
  return line.slice(label.length + 2).trim();
}

function readNumberFrom(text: string, label: string): number {
  return Number(readValueFrom(text, label));
}

async function stopFakeProcess(process: ChildProcessWithoutNullStreams): Promise<void> {
  if (process.exitCode !== null || process.signalCode !== null) return;
  await new Promise<void>((resolveExit) => {
    const timeout = setTimeout(() => resolveExit(), 5_000);
    process.once('exit', () => {
      clearTimeout(timeout);
      resolveExit();
    });
    process.kill('SIGTERM');
  });
  if (process.exitCode === null && process.signalCode === null) process.kill('SIGKILL');
}

function fetchSnapshot(url: string, init: { headers: Record<string, string> }): Promise<SnapshotResponse> {
  return new Promise((resolveResponse, rejectResponse) => {
    const request = httpGet(url, { headers: init.headers }, (response) => {
      const headers = response.headers;
      const chunks: Buffer[] = [];
      response.on('data', (chunk: Buffer) => chunks.push(chunk));
      response.on('end', () => {
        const body = Buffer.concat(chunks);
        resolveResponse({
          status: response.statusCode ?? 0,
          headers: { get: (name) => {
            const value = headers[name.toLowerCase()];
            return Array.isArray(value) ? value.join(', ') : value ?? null;
          } },
          blob: async () => new Blob([body]),
          json: async () => JSON.parse(body.toString()),
        });
      });
    });
    request.on('error', rejectResponse);
  });
}

function delay(milliseconds: number): Promise<void> {
  return new Promise((resolveDelay) => setTimeout(resolveDelay, milliseconds));
}
