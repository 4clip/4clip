/* eslint-disable import/first */
const mockValues = new Map<string, string>();

jest.mock('expo-secure-store', () => ({
  AFTER_FIRST_UNLOCK: 'AFTER_FIRST_UNLOCK',
  getItemAsync: jest.fn(async (key: string) => mockValues.get(key) ?? null),
  setItemAsync: jest.fn(async (key: string, value: string) => { mockValues.set(key, value) }),
  deleteItemAsync: jest.fn(async (key: string) => { mockValues.delete(key) }),
}));

import * as SecureStore from 'expo-secure-store';
import { clearToken, forgetTake, getKnownTakes, getToken, rememberTake, renameTake, saveToken } from '../storage/takeStorage';

describe('takeStorage', () => {
  const take = { name: 'Take do auditório', host: 'take.local', port: 4600, httpPort: 4700, lastUsed: 123 };

  beforeEach(() => {
    mockValues.clear();
    jest.clearAllMocks();
  });

  it('guarda e remove o token por endereço e porta WebSocket', async () => {
    await saveToken(take.host, take.port, 'stk_secret');
    await expect(getToken(take.host, take.port)).resolves.toBe('stk_secret');
    expect(SecureStore.setItemAsync).toHaveBeenCalledWith(
      'take.token.take.local.4600', 'stk_secret', { keychainAccessible: 'AFTER_FIRST_UNLOCK' },
    );
    await clearToken(take.host, take.port);
    await expect(getToken(take.host, take.port)).resolves.toBeNull();
  });

  it('aplica a porta HTTP padrão a Takes gravados antes desta etapa', async () => {
    mockValues.set('take.known-takes', JSON.stringify([{ name: 'Antigo', host: 'take.local', port: 4600, lastUsed: 1 }]));
    await expect(getKnownTakes()).resolves.toEqual([
      { name: 'Antigo', host: 'take.local', port: 4600, httpPort: 4601, lastUsed: 1 },
    ]);
  });

  it('lembra um Take com sua porta HTTP', async () => {
    await expect(rememberTake(take)).resolves.toEqual([take]);
    await expect(getKnownTakes()).resolves.toEqual([take]);
  });

  it('mantém o apelido local quando o Take reconecta com outro nome', async () => {
    await rememberTake({ ...take, name: 'Mesa principal' });
    await expect(rememberTake({ ...take, name: 'take.local' })).resolves.toEqual([
      { ...take, name: 'Mesa principal' },
    ]);
  });

  it('renomeia somente o apelido local', async () => {
    await rememberTake(take);
    await expect(renameTake(take.host, take.port, 'Mesa principal')).resolves.toEqual([
      { ...take, name: 'Mesa principal' },
    ]);
    expect(mockValues.get('take.known-takes')).toContain('Mesa principal');
  });

  it('esquece o Take e apaga o token salvo', async () => {
    await rememberTake(take);
    await saveToken(take.host, take.port, 'stk_secret');
    await expect(forgetTake(take.host, take.port)).resolves.toEqual([]);
    await expect(getToken(take.host, take.port)).resolves.toBeNull();
    await expect(getKnownTakes()).resolves.toEqual([]);
  });
});
