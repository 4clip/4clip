import { buildSnapshotUrl, HttpSnapshotSource, type SnapshotResponse } from '../api/HttpSnapshotSource';

function response(status: number, contentType: string | null = 'image/jpeg'): SnapshotResponse {
  return { status, headers: { get: () => contentType }, blob: jest.fn().mockResolvedValue(new Blob()) };
}

describe('HttpSnapshotSource', () => {
  it('monta URL de program, input e limita a largura a 640', () => {
    expect(buildSnapshotUrl('192.168.0.10', 4601, 'program', 16))
      .toBe('http://192.168.0.10:4601/api/v1/snapshot?target=program&w=16');
    expect(buildSnapshotUrl('::1', 4601, { inputId: 7 }, 900))
      .toBe('http://[::1]:4601/api/v1/snapshot?input=id:7&w=640');
    expect(buildSnapshotUrl('take.local', 4700, 'preview', 320))
      .toBe('http://take.local:4700/api/v1/snapshot?target=preview&w=320');
  });

  it('envia Bearer e habilita somente para JPEG HTTP 200', async () => {
    const fetcher = jest.fn().mockResolvedValue(response(200, 'image/jpeg; charset=binary'));
    const source = new HttpSnapshotSource({ fetcher });
    await expect(source.connect({ host: 'take.local', httpPort: 4700, token: 'stk_secret' })).resolves.toBe(true);
    expect(fetcher).toHaveBeenCalledWith(
      'http://take.local:4700/api/v1/snapshot?target=program&w=16',
      { headers: { Authorization: 'Bearer stk_secret' } },
    );
  });

  it.each([response(404), response(200, 'image/png')])('mantém a prévia desligada se a detecção falhar', async (result) => {
    const fetcher = jest.fn().mockResolvedValue(result);
    const source = new HttpSnapshotSource({ fetcher });
    await expect(source.connect({ host: 'take.local', httpPort: 4601, token: 'stk_secret' })).resolves.toBe(false);
    await expect(source.connect({ host: 'take.local', httpPort: 4601, token: 'stk_secret' })).resolves.toBe(false);
    expect(fetcher).toHaveBeenCalledTimes(1);
    source.disconnect();
    await source.connect({ host: 'take.local', httpPort: 4601, token: 'stk_secret' });
    expect(fetcher).toHaveBeenCalledTimes(2);
  });

  it('mantém a prévia desligada quando a detecção lança erro', async () => {
    const fetcher = jest.fn().mockRejectedValue(new Error('sem endpoint'));
    const source = new HttpSnapshotSource({ fetcher });
    await expect(source.connect({ host: 'take.local', httpPort: 4601, token: 'stk_secret' })).resolves.toBe(false);
    expect(await source.getSnapshot('program')).toBeNull();
    expect(fetcher).toHaveBeenCalledTimes(1);
  });
});
