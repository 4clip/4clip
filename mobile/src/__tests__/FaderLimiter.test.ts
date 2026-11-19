import { FaderLimiter } from '../utils/FaderLimiter';

describe('FaderLimiter', () => {
  afterEach(() => jest.useRealTimers());

  it('limita mudanças a cerca de 15 por segundo e envia o valor final ao soltar', () => {
    jest.useFakeTimers();
    jest.setSystemTime(0);
    const sent: { value: number; at: number }[] = [];
    const limiter = new FaderLimiter((value) => sent.push({ value, at: Date.now() }));

    limiter.change(10);
    for (let value = 11; value <= 110; value += 1) {
      jest.advanceTimersByTime(10);
      limiter.change(value);
    }
    const activeChanges = [...sent];
    expect(activeChanges.length).toBeLessThanOrEqual(17);
    for (let index = 1; index < activeChanges.length; index += 1) {
      expect(activeChanges[index].at - activeChanges[index - 1].at).toBeGreaterThanOrEqual(67);
    }

    limiter.finish(73);
    expect(sent.at(-1)?.value).toBe(73);
    expect(sent.at(-1)?.at).toBe(Date.now());
    limiter.dispose();
  });

  it('envia imediatamente, guarda o último arraste e clampa a faixa', () => {
    jest.useFakeTimers();
    jest.setSystemTime(0);
    const sent: number[] = [];
    const limiter = new FaderLimiter((value) => sent.push(value));
    limiter.change(120);
    limiter.change(20);
    limiter.change(30);
    expect(sent).toEqual([100]);
    jest.advanceTimersByTime(67);
    expect(sent).toEqual([100, 30]);
    limiter.finish(-10);
    expect(sent).toEqual([100, 30, 0]);
  });
});
