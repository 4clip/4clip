import { buildSnapshotUrl, HttpSnapshotSource, type SnapshotResponse } from '../api/HttpSnapshotSource';

function response(status: number, contentType: string | null = 'image/jpeg', headers: Record<string, string> = {}, body: unknown = {}) : SnapshotResponse {
  return {
    status,
    headers: { get: (name) => headers[name.toLowerCase()] ?? (name.toLowerCase() === 'content-type' ? contentType : null) },
    blob: jest.fn().mockResolvedValue(new Blob()),
    json: jest.fn().mockResolvedValue(body),
  };
}

describe('HttpSnapshotSource', () => {
  it('monta URLs com as larguras finais permitidas e a porta HTTP recebida', () => {
    expect(buildSnapshotUrl('192.168.0.10', 4700, 'program', 16))
      .toBe('http://192.168.0.10:4700/api/v1/snapshot?target=program&w=160');
    expect(buildSnapshotUrl('::1', 4601, { inputId: 7 }, 320))
      .toBe('http://[::1]:4601/api/v1/snapshot?input=id:7&w=320');
    expect(buildSnapshotUrl('fourclip.local', 4700, 'preview', 481))
      .toBe('http://fourclip.local:4700/api/v1/snapshot?target=preview&w=640');
    expect(() => buildSnapshotUrl('fourclip.local', null, 'preview')).toThrow();
  });

  it('envia Bearer e habilita somente para JPEG HTTP 200', async () => {
    const fetcher = jest.fn().mockResolvedValue(response(200, 'image/jpeg; charset=binary'));
    const source = new HttpSnapshotSource({ fetcher });
    await expect(source.connect({ host: 'fourclip.local', httpPort: 4700, token: 'stk_secret' })).resolves.toBe(true);
    expect(fetcher).toHaveBeenCalledWith(
      'http://fourclip.local:4700/api/v1/snapshot?target=program&w=160',
      { headers: { Authorization: 'Bearer stk_secret' } },
    );
  });

  it('trata Retry-After de 1 segundo como prévia disponível e respeita a espera', async () => {
    let now = 10_000;
    const fetcher = jest.fn()
      .mockResolvedValueOnce(response(503, null, { 'retry-after': '1' }))
      .mockResolvedValue(response(200));
    const source = new HttpSnapshotSource({ fetcher, now: () => now });
    await expect(source.connect({ host: 'fourclip.local', httpPort: 4601, token: 'stk_secret' })).resolves.toBe(true);
    expect(await source.getSnapshot('program')).toBeNull();
    expect(fetcher).toHaveBeenCalledTimes(1);
    now += 1_000;
    await source.getSnapshot('program');
    expect(fetcher).toHaveBeenCalledTimes(2);
    expect(fetcher.mock.calls[1][0]).toBe('http://fourclip.local:4601/api/v1/snapshot?target=program&w=480');
  });

  it('desliga até reconectar quando o motor não gera imagens', async () => {
    const fetcher = jest.fn().mockResolvedValue(response(503, null, { 'retry-after': '30' }, { code: 'not_available' }));
    const source = new HttpSnapshotSource({ fetcher });
    await expect(source.connect({ host: 'fourclip.local', httpPort: 4601, token: 'stk_secret' })).resolves.toBe(false);
    expect(await source.getSnapshot('program')).toBeNull();
    expect(fetcher).toHaveBeenCalledTimes(1);
    source.disconnect();
    await expect(source.connect({ host: 'fourclip.local', httpPort: 4601, token: 'stk_secret' })).resolves.toBe(false);
    expect(fetcher).toHaveBeenCalledTimes(2);
  });

  it('para só a miniatura que recebe 404', async () => {
    const fetcher = jest.fn()
      .mockResolvedValueOnce(response(200))
      .mockResolvedValueOnce(response(404, 'application/json'))
      .mockResolvedValue(response(200));
    const source = new HttpSnapshotSource({ fetcher });
    await source.connect({ host: 'fourclip.local', httpPort: 4601, token: 'stk_secret' });
    await source.getSnapshot({ inputId: 99 });
    await source.getSnapshot({ inputId: 99 });
    await source.getSnapshot('preview');
    expect(fetcher).toHaveBeenCalledTimes(3);
    expect(fetcher.mock.calls[1][0]).toContain('input=id:99&w=320');
    expect(fetcher.mock.calls[2][0]).toContain('target=preview&w=480');
  });

  it.each([401, 403])('desliga e registra a prévia se a autorização retorna HTTP %s', async (status) => {
    const fetcher = jest.fn().mockResolvedValueOnce(response(200)).mockResolvedValue(response(status, 'application/json'));
    const source = new HttpSnapshotSource({ fetcher });
    const warn = jest.spyOn(console, 'warn').mockImplementation(() => undefined);
    await source.connect({ host: 'fourclip.local', httpPort: 4601, token: 'stk_secret' });
    await source.getSnapshot('program');
    await source.getSnapshot('preview');
    expect(fetcher).toHaveBeenCalledTimes(2);
    expect(warn).toHaveBeenCalledTimes(1);
    warn.mockRestore();
  });

  it.each([response(404), response(200, 'image/png')])('mantém a prévia desligada se a detecção falhar', async (result) => {
    const fetcher = jest.fn().mockResolvedValue(result);
    const source = new HttpSnapshotSource({ fetcher });
    await expect(source.connect({ host: 'fourclip.local', httpPort: 4601, token: 'stk_secret' })).resolves.toBe(false);
    await expect(source.connect({ host: 'fourclip.local', httpPort: 4601, token: 'stk_secret' })).resolves.toBe(false);
    expect(fetcher).toHaveBeenCalledTimes(1);
    source.disconnect();
    await source.connect({ host: 'fourclip.local', httpPort: 4601, token: 'stk_secret' });
    expect(fetcher).toHaveBeenCalledTimes(2);
  });

  it('não faz pedido quando a API HTTP está desligada', async () => {
    const fetcher = jest.fn();
    const source = new HttpSnapshotSource({ fetcher });
    await expect(source.connect({ host: 'fourclip.local', httpPort: null, token: 'stk_secret' })).resolves.toBe(false);
    expect(fetcher).not.toHaveBeenCalled();
  });

  it('mantém a prévia desligada quando a detecção lança erro', async () => {
    const fetcher = jest.fn().mockRejectedValue(new Error('sem endpoint'));
    const source = new HttpSnapshotSource({ fetcher });
    await expect(source.connect({ host: 'fourclip.local', httpPort: 4601, token: 'stk_secret' })).resolves.toBe(false);
    expect(await source.getSnapshot('program')).toBeNull();
    expect(fetcher).toHaveBeenCalledTimes(1);
  });
});
