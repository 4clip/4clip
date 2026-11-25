import { RequestRegistry } from '../api/RequestRegistry';
import { emptyFourclipState } from '../api/reducer';

describe('RequestRegistry', () => {
  afterEach(() => jest.useRealTimers());

  it('casa resultados de função pelo id e não confunde estados', async () => {
    const registry = new RequestRegistry();
    let id = '';
    const pending = registry.request('function', (value) => { id = value; });
    expect(registry.resolveState(id, emptyFourclipState)).toBe(false);
    expect(registry.resolveResult(id, { ok: true, code: 'done' })).toBe(true);
    await expect(pending).resolves.toEqual({ ok: true, code: 'done' });
  });

  it('preserva dados extras de resultados de função', async () => {
    const registry = new RequestRegistry();
    let id = '';
    const pending = registry.request('function', (value) => { id = value; });
    const result = { ok: true, results: [{ hymnal: 'Harpa Cristã', number: 12, title: 'Graça Excelsa' }] };
    expect(registry.resolveResult(id, result)).toBe(true);
    await expect(pending).resolves.toEqual(result);
  });

  it('resolve o estado correspondente ao id', async () => {
    const registry = new RequestRegistry();
    let id = '';
    const pending = registry.request('state', (value) => { id = value; });
    expect(registry.resolveState(id, emptyFourclipState)).toBe(true);
    await expect(pending).resolves.toBe(emptyFourclipState);
  });

  it('rejeita a solicitação quando o tempo termina', async () => {
    jest.useFakeTimers();
    const registry = new RequestRegistry(undefined, 25);
    const pending = registry.request('state', () => undefined);
    const assertion = expect(pending).rejects.toThrow('O 4clip não respondeu ao estado.');
    jest.advanceTimersByTime(25);
    await assertion;
  });

  it('rejeita todas as solicitações em aberto', async () => {
    const registry = new RequestRegistry();
    const first = registry.request('function', () => undefined);
    const second = registry.request('state', () => undefined);
    const assertions = [expect(first).rejects.toThrow('interrompida.'), expect(second).rejects.toThrow('interrompida.')];
    registry.rejectAll(new Error('Conexão interrompida.'));
    await Promise.all(assertions);
  });
});
