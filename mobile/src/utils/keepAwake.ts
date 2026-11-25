import type { ConnectionStatus } from '../api/protocol';

export const KeepAwakeTag = 'fourclip-remoto-conectado';

export interface KeepAwakeApi {
  activate(tag: string): Promise<unknown>;
  deactivate(tag: string): Promise<unknown>;
}

// Tela sempre ligada enquanto o app está conectado (ou reconectando). Nunca rejeita: desligar sem
// ter ligado (o app abre desconectado) é recusado em algumas plataformas e não é erro.
export async function syncKeepAwake(status: ConnectionStatus, api: KeepAwakeApi): Promise<void> {
  const keep = status === 'connected' || status === 'reconnecting';
  try {
    await (keep ? api.activate(KeepAwakeTag) : api.deactivate(KeepAwakeTag));
  } catch {
    // Sem tela sempre ligada o app continua funcionando.
  }
}
