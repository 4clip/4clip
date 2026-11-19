export type CloseAction = 'operator-disconnected' | 'clear-token' | 'retry-slowly' | 'retry' | 'protocol-error';

const closeActions: Record<number, CloseAction> = {
  4000: 'operator-disconnected',
  4001: 'clear-token',
  4003: 'retry-slowly',
  1001: 'retry',
  1009: 'protocol-error',
};

export function actionForCloseCode(code: number): CloseAction {
  return closeActions[code] ?? 'retry';
}
