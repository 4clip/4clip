/* eslint-disable import/first */
const mockValues = new Map<string, string>();

jest.mock('expo-secure-store', () => ({
  AFTER_FIRST_UNLOCK: 'AFTER_FIRST_UNLOCK',
  getItemAsync: jest.fn(async (key: string) => mockValues.get(key) ?? null),
  setItemAsync: jest.fn(async (key: string, value: string) => { mockValues.set(key, value) }),
  deleteItemAsync: jest.fn(async (key: string) => { mockValues.delete(key) }),
}));

import * as SecureStore from 'expo-secure-store';
import { clearToken, forgetAiro, getKnownAiros, getToken, rememberAiro, renameAiro, saveToken } from '../storage/airoStorage';

describe('airoStorage', () => {
  const airo = { name: 'Airo do auditório', host: 'airo.local', port: 4600, httpPort: 4700, lastUsed: 123 };

  beforeEach(() => {
    mockValues.clear();
    jest.clearAllMocks();
  });

  it('guarda e remove o token por endereço e porta WebSocket', async () => {
    await saveToken(airo.host, airo.port, 'stk_secret');
    await expect(getToken(airo.host, airo.port)).resolves.toBe('stk_secret');
    expect(SecureStore.setItemAsync).toHaveBeenCalledWith(
      'airo.token.airo.local.4600', 'stk_secret', { keychainAccessible: 'AFTER_FIRST_UNLOCK' },
    );
    await clearToken(airo.host, airo.port);
    await expect(getToken(airo.host, airo.port)).resolves.toBeNull();
  });

  it('aplica a porta HTTP padrão a Airos gravados antes desta etapa', async () => {
    mockValues.set('airo.known-airos', JSON.stringify([{ name: 'Antigo', host: 'airo.local', port: 4600, lastUsed: 1 }]));
    await expect(getKnownAiros()).resolves.toEqual([
      { name: 'Antigo', host: 'airo.local', port: 4600, httpPort: 4601, lastUsed: 1 },
    ]);
  });

  it('lembra um Airo com sua porta HTTP', async () => {
    await expect(rememberAiro(airo)).resolves.toEqual([airo]);
    await expect(getKnownAiros()).resolves.toEqual([airo]);
  });

  it('mantém o apelido local quando o Airo reconecta com outro nome', async () => {
    await rememberAiro({ ...airo, name: 'Mesa principal' });
    await expect(rememberAiro({ ...airo, name: 'airo.local' })).resolves.toEqual([
      { ...airo, name: 'Mesa principal' },
    ]);
  });

  it('renomeia somente o apelido local', async () => {
    await rememberAiro(airo);
    await expect(renameAiro(airo.host, airo.port, 'Mesa principal')).resolves.toEqual([
      { ...airo, name: 'Mesa principal' },
    ]);
    expect(mockValues.get('airo.known-airos')).toContain('Mesa principal');
  });

  it('esquece o Airo e apaga o token salvo', async () => {
    await rememberAiro(airo);
    await saveToken(airo.host, airo.port, 'stk_secret');
    await expect(forgetAiro(airo.host, airo.port)).resolves.toEqual([]);
    await expect(getToken(airo.host, airo.port)).resolves.toBeNull();
    await expect(getKnownAiros()).resolves.toEqual([]);
  });
});
