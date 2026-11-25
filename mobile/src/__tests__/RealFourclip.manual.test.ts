// Teste manual contra um 4clip de verdade (não roda no CI nem no `npx jest` comum).
// No 4clip: Configurações › API e WebSocket, ligue o WebSocket e a API HTTP e toque em
// "Gerar código". Depois, de dentro de mobile/:
//   FOURCLIP_REAL_HOST=127.0.0.1 FOURCLIP_REAL_CODE=459109 npx jest RealFourclip
// FOURCLIP_REAL_PORT (padrão 4600) troca a porta. O código vale uma vez: cada execução precisa de outro.
import { get as httpGet } from 'node:http';
import WebSocket from 'ws';
import { FourclipClient, type FourclipClientStorage, type FourclipSocket } from '../api/FourclipClient';
import { HttpSnapshotSource, type SnapshotResponse } from '../api/HttpSnapshotSource';

const host = process.env.FOURCLIP_REAL_HOST ?? '';
const port = Number(process.env.FOURCLIP_REAL_PORT ?? 4600);
const code = process.env.FOURCLIP_REAL_CODE ?? '';
const describeReal = host && code ? describe : describe.skip;

jest.setTimeout(60_000);

describeReal('4clip de verdade com o FourclipClient real', () => {
  const tokens: string[] = [];
  const clients: FourclipClient[] = [];

  afterAll(() => clients.forEach((client) => client.disconnect()));

  it('pareia pelo código e recebe o estado com identidade e permissões', async () => {
    const client = createClient(storageWith(tokens));
    await client.connect({ host, port, httpPort: null, pairingCode: code });
    await waitFor(() => client.getStatus() === 'connected' && client.getCurrentState().inputs.length > 0, 'conectar e receber o state');
    expect(tokens).toHaveLength(1);
    const state = client.getCurrentState();
    expect(state.project).toBeTruthy();
    expect(state.host).toBeTruthy();
    expect(state.wsPort).toBe(port);
    expect(client.getPermissions()).toEqual(expect.arrayContaining(['read', 'inputs', 'audio']));
  });

  it('troca preview e program, liga overlay e mexe no volume pelos eventos', async () => {
    const client = await connectWithToken();
    const inputs = client.getCurrentState().inputs;
    const target = inputs.find((input) => input.id !== client.getCurrentState().program?.id) ?? inputs[0];

    await expect(client.call('PreviewInput', { input: `id:${target.id}` })).resolves.toMatchObject({ ok: true });
    await waitFor(() => client.getCurrentState().preview?.id === target.id, 'preview mudar');
    await expect(client.call('Cut')).resolves.toMatchObject({ ok: true });
    await waitFor(() => client.getCurrentState().program?.id === target.id, 'program mudar');

    await expect(client.call('OverlayInput1In', { input: `id:${target.id}` })).resolves.toMatchObject({ ok: true });
    await waitFor(() => client.getCurrentState().overlays[0]?.id === target.id, 'overlay 1 ligar');
    await expect(client.call('OverlayInput1Out')).resolves.toMatchObject({ ok: true });
    await waitFor(() => !client.getCurrentState().overlays[0], 'overlay 1 desligar');

    const channel = client.getCurrentState().audio.channels.find((item) => !item.master);
    if (channel) {
      await expect(client.call('SetVolume', { input: channel.number, value: 40 })).resolves.toMatchObject({ ok: true });
      await waitFor(() => client.getCurrentState().audio.channels.find((item) => item.number === channel.number)?.volume === 40, 'volume mudar');
    }
  });

  it('recusa transmitir sem a permissão de transmissão', async () => {
    const client = await connectWithToken();
    await expect(client.call('StartStreaming')).resolves.toMatchObject({ ok: false, code: 'forbidden' });
  });

  it('busca hino quando o Meu Hinário está ativo, ou responde not_available', async () => {
    const client = await connectWithToken();
    const result = await client.call('HymnSearch', { query: '1', limit: 3 });
    if (result.ok) expect(Array.isArray((result as { results?: unknown }).results)).toBe(true);
    else expect(result.code).toBe('not_available');
  });

  it('entrega a prévia JPEG do program quando a API HTTP está ligada', async () => {
    const client = await connectWithToken();
    const httpPort = client.getCurrentState().httpPort;
    if (!httpPort) return;
    const snapshots = new HttpSnapshotSource({ fetcher: fetchSnapshot });
    await expect(snapshots.connect({ host, httpPort, token: tokens[0] })).resolves.toBe(true);
    snapshots.disconnect();
  });

  async function connectWithToken(): Promise<FourclipClient> {
    const client = createClient(storageWith([], tokens[0]));
    await client.connect({ host, port, httpPort: null, token: tokens[0] });
    await waitFor(() => client.getStatus() === 'connected' && client.getCurrentState().inputs.length > 0, 'reconectar com o token');
    return client;
  }

  function createClient(storage: FourclipClientStorage): FourclipClient {
    const client = new FourclipClient({
      createSocket: (url) => new WebSocket(url) as unknown as FourclipSocket,
      storage,
      clientName: 'Teste com o 4clip de verdade',
    });
    clients.push(client);
    return client;
  }
});

function storageWith(saved: string[], token?: string): FourclipClientStorage {
  return {
    getToken: jest.fn().mockResolvedValue(token ?? null),
    saveToken: jest.fn(async (_host, _port, value) => { saved.push(value); }),
    clearToken: jest.fn().mockResolvedValue(undefined),
  };
}

async function waitFor(predicate: () => boolean, description: string, timeout = 10_000): Promise<void> {
  const deadline = Date.now() + timeout;
  while (Date.now() < deadline) {
    if (predicate()) return;
    await new Promise((resolveDelay) => setTimeout(resolveDelay, 25));
  }
  throw new Error(`Tempo esgotado aguardando ${description}`);
}

function fetchSnapshot(url: string, init: { headers: Record<string, string> }): Promise<SnapshotResponse> {
  return new Promise((resolveResponse, rejectResponse) => {
    httpGet(url, { headers: init.headers }, (response) => {
      const chunks: Buffer[] = [];
      response.on('data', (chunk: Buffer) => chunks.push(chunk));
      response.on('end', () => {
        const body = Buffer.concat(chunks);
        resolveResponse({
          status: response.statusCode ?? 0,
          headers: { get: (name: string) => (response.headers[name.toLowerCase()] as string | undefined) ?? null },
          blob: async () => new Blob([body]),
          json: async () => JSON.parse(body.toString()),
        });
      });
    }).on('error', rejectResponse);
  });
}
