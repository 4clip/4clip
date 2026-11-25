/* eslint-disable import/first */
const mockValues = new Map<string, string>();

jest.mock('expo-secure-store', () => ({
  AFTER_FIRST_UNLOCK: 'AFTER_FIRST_UNLOCK',
  getItemAsync: jest.fn(async (key: string) => mockValues.get(key) ?? null),
  setItemAsync: jest.fn(async (key: string, value: string) => { mockValues.set(key, value) }),
  deleteItemAsync: jest.fn(async (key: string) => { mockValues.delete(key) }),
}));

import * as SecureStore from 'expo-secure-store';
import { clearToken, forgetFourclip, getKnownFourclips, getToken, rememberFourclip, renameFourclip, saveToken } from '../storage/fourclipStorage';

describe('fourclipStorage', () => {
  const fourclip = { name: '4clip do auditório', host: 'fourclip.local', port: 4600, httpPort: 4700, lastUsed: 123 };

  beforeEach(() => {
    mockValues.clear();
    jest.clearAllMocks();
  });

  it('guarda e remove o token por endereço e porta WebSocket', async () => {
    await saveToken(fourclip.host, fourclip.port, 'stk_secret');
    await expect(getToken(fourclip.host, fourclip.port)).resolves.toBe('stk_secret');
    expect(SecureStore.setItemAsync).toHaveBeenCalledWith(
      'fourclip.token.fourclip.local.4600', 'stk_secret', { keychainAccessible: 'AFTER_FIRST_UNLOCK' },
    );
    await clearToken(fourclip.host, fourclip.port);
    await expect(getToken(fourclip.host, fourclip.port)).resolves.toBeNull();
  });

  it('aplica a porta HTTP padrão a 4clips gravados antes desta etapa', async () => {
    mockValues.set('fourclip.known-fourclips', JSON.stringify([{ name: 'Antigo', host: 'fourclip.local', port: 4600, lastUsed: 1 }]));
    await expect(getKnownFourclips()).resolves.toEqual([
      { name: 'Antigo', host: 'fourclip.local', port: 4600, httpPort: 4601, lastUsed: 1 },
    ]);
  });

  it('lembra um 4clip com sua porta HTTP', async () => {
    await expect(rememberFourclip(fourclip)).resolves.toEqual([fourclip]);
    await expect(getKnownFourclips()).resolves.toEqual([fourclip]);
  });

  it('mantém o apelido local quando o 4clip reconecta com outro nome', async () => {
    await rememberFourclip({ ...fourclip, name: 'Mesa principal' });
    await expect(rememberFourclip({ ...fourclip, name: 'fourclip.local' })).resolves.toEqual([
      { ...fourclip, name: 'Mesa principal' },
    ]);
  });

  it('renomeia somente o apelido local', async () => {
    await rememberFourclip(fourclip);
    await expect(renameFourclip(fourclip.host, fourclip.port, 'Mesa principal')).resolves.toEqual([
      { ...fourclip, name: 'Mesa principal' },
    ]);
    expect(mockValues.get('fourclip.known-fourclips')).toContain('Mesa principal');
  });

  it('esquece o 4clip e apaga o token salvo', async () => {
    await rememberFourclip(fourclip);
    await saveToken(fourclip.host, fourclip.port, 'stk_secret');
    await expect(forgetFourclip(fourclip.host, fourclip.port)).resolves.toEqual([]);
    await expect(getToken(fourclip.host, fourclip.port)).resolves.toBeNull();
    await expect(getKnownFourclips()).resolves.toEqual([]);
  });
});
