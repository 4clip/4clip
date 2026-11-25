import { KeepAwakeTag, syncKeepAwake, type KeepAwakeApi } from '../utils/keepAwake';

function makeApi(overrides: Partial<KeepAwakeApi> = {}): KeepAwakeApi {
  return {
    activate: jest.fn().mockResolvedValue(true),
    deactivate: jest.fn().mockResolvedValue(true),
    ...overrides,
  };
}

describe('syncKeepAwake', () => {
  it('liga a tela sempre ligada conectado e reconectando', async () => {
    const api = makeApi();
    await syncKeepAwake('connected', api);
    await syncKeepAwake('reconnecting', api);
    expect(api.activate).toHaveBeenCalledTimes(2);
    expect(api.activate).toHaveBeenCalledWith(KeepAwakeTag);
    expect(api.deactivate).not.toHaveBeenCalled();
  });

  it('desliga nos outros estados', async () => {
    const api = makeApi();
    await syncKeepAwake('disconnected', api);
    expect(api.deactivate).toHaveBeenCalledWith(KeepAwakeTag);
  });

  it('não rejeita quando o sistema recusa desligar sem ter ligado', async () => {
    const api = makeApi({ deactivate: jest.fn().mockRejectedValue(new Error('The wake lock has not activated yet')) });
    await expect(syncKeepAwake('disconnected', api)).resolves.toBeUndefined();
  });

  it('não rejeita quando o sistema recusa ligar', async () => {
    const api = makeApi({ activate: jest.fn().mockRejectedValue(new Error('sem suporte')) });
    await expect(syncKeepAwake('connected', api)).resolves.toBeUndefined();
  });
});
