import * as SecureStore from 'expo-secure-store';

export interface KnownTake {
  name: string;
  host: string;
  port: number;
  lastUsed: number;
}

const KNOWN_TAKES_KEY = 'take.known-takes';

function tokenKey(host: string, port: number): string {
  return `take.token.${encodeURIComponent(host)}.${port}`;
}

export async function getToken(host: string, port: number): Promise<string | null> {
  return SecureStore.getItemAsync(tokenKey(host, port));
}

export async function saveToken(host: string, port: number, token: string): Promise<void> {
  await SecureStore.setItemAsync(tokenKey(host, port), token, {
    keychainAccessible: SecureStore.AFTER_FIRST_UNLOCK,
  });
}

export async function clearToken(host: string, port: number): Promise<void> {
  await SecureStore.deleteItemAsync(tokenKey(host, port));
}

export async function getKnownTakes(): Promise<KnownTake[]> {
  const raw = await SecureStore.getItemAsync(KNOWN_TAKES_KEY);
  if (!raw) return [];
  try {
    const value: unknown = JSON.parse(raw);
    return Array.isArray(value) ? (value as KnownTake[]) : [];
  } catch {
    return [];
  }
}

export async function rememberTake(take: KnownTake): Promise<KnownTake[]> {
  const current = await getKnownTakes();
  const remaining = current.filter((item) => !(item.host === take.host && item.port === take.port));
  const next = [take, ...remaining].slice(0, 20);
  await SecureStore.setItemAsync(KNOWN_TAKES_KEY, JSON.stringify(next));
  return next;
}
