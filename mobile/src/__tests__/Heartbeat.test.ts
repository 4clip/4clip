import { Heartbeat } from '../api/Heartbeat';

describe('Heartbeat', () => {
  afterEach(() => jest.useRealTimers());

  it('envia ping no intervalo e mede a latência ao receber pong', () => {
    jest.useFakeTimers();
    let now = 100;
    const heartbeat = new Heartbeat({ nextId: () => '7', now: () => now });
    const send = jest.fn();
    const latency = jest.fn();
    heartbeat.start(send, latency, jest.fn());
    jest.advanceTimersByTime(5_000);
    expect(send).toHaveBeenCalledWith('7');
    now += 42;
    expect(heartbeat.receivePong('7')).toBe(true);
    expect(latency).toHaveBeenCalledWith(42);
    expect(heartbeat.receivePong('7')).toBe(false);
    heartbeat.stop();
  });

  it('avisa quando o pong expira e cancela timers ao parar', () => {
    jest.useFakeTimers();
    let sequence = 0;
    const heartbeat = new Heartbeat({ nextId: () => String(++sequence), intervalMs: 10, timeoutMs: 20 });
    const timeout = jest.fn();
    heartbeat.start(jest.fn(), jest.fn(), timeout);
    jest.advanceTimersByTime(30);
    expect(timeout).toHaveBeenCalledTimes(1);
    heartbeat.stop();
    jest.advanceTimersByTime(100);
    expect(timeout).toHaveBeenCalledTimes(1);
  });
});
