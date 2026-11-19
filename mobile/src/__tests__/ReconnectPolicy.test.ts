import { actionForCloseCode } from '../api/closeCodes';
import { ReconnectPolicy } from '../api/ReconnectPolicy';

describe('ReconnectPolicy', () => {
  it('percorre os intervalos definidos e mantém o máximo', () => {
    const policy = new ReconnectPolicy();
    expect([policy.nextDelay(), policy.nextDelay(), policy.nextDelay(), policy.nextDelay(), policy.nextDelay()])
      .toEqual([500, 1_000, 2_000, 5_000, 5_000]);
  });

  it('usa espera longa para limite de celulares e pode zerar', () => {
    const policy = new ReconnectPolicy();
    expect(policy.nextDelay(true)).toBe(5_000);
    policy.nextDelay();
    policy.reset();
    expect(policy.nextDelay()).toBe(500);
  });
});

describe('actionForCloseCode', () => {
  it.each([
    [4000, 'operator-disconnected'], [4001, 'clear-token'], [4003, 'retry-slowly'],
    [1001, 'retry'], [1009, 'protocol-error'], [1006, 'retry'],
  ] as const)('mapeia o fechamento %i', (code, action) => {
    expect(actionForCloseCode(code)).toBe(action);
  });
});
