import * as SecureStore from 'expo-secure-store';
import { DEFAULT_HTTP_PORT } from '../api/protocol';

export interface KnownTake {
  name: string;
  host: string;
  port: number;
  httpPort: number | null;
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
    if (!Array.isArray(value)) return [];
    return value.flatMap((entry) => {
      if (!entry || typeof entry !== 'object') return [];
      const take = entry as Partial<KnownTake>;
      if (typeof take.name !== 'string' || typeof take.host !== 'string' ||
        typeof take.port !== 'number' || typeof take.lastUsed !== 'number') return [];
      const savedHttpPort = take.httpPort;
      const httpPort = savedHttpPort === null ? null
        : typeof savedHttpPort === 'number' && Number.isInteger(savedHttpPort) && savedHttpPort >= 1 && savedHttpPort <= 65535
          ? savedHttpPort
          : DEFAULT_HTTP_PORT;
      return [{ name: take.name, host: take.host, port: take.port, httpPort, lastUsed: take.lastUsed }];
    });
  } catch {
    return [];
  }
}

export async function rememberTake(take: KnownTake): Promise<KnownTake[]> {
  const current = await getKnownTakes();
  const previous = current.find((item) => item.host === take.host && item.port === take.port);
  const remaining = current.filter((item) => !(item.host === take.host && item.port === take.port));
  const next = [{ ...take, name: previous?.name ?? take.name }, ...remaining].slice(0, 20);
  await SecureStore.setItemAsync(KNOWN_TAKES_KEY, JSON.stringify(next));
  return next;
}

export async function renameTake(host: string, port: number, name: string): Promise<KnownTake[]> {
  const current = await getKnownTakes();
  const next = current.map((take) => take.host === host && take.port === port ? { ...take, name } : take);
  await SecureStore.setItemAsync(KNOWN_TAKES_KEY, JSON.stringify(next));
  return next;
}

export async function forgetTake(host: string, port: number): Promise<KnownTake[]> {
  const current = await getKnownTakes();
  await SecureStore.deleteItemAsync(tokenKey(host, port));
  const next = current.filter((take) => !(take.host === host && take.port === port));
  await SecureStore.setItemAsync(KNOWN_TAKES_KEY, JSON.stringify(next));
  return next;
}
