import * as SecureStore from 'expo-secure-store';
import { DEFAULT_HTTP_PORT } from '../api/protocol';

export interface KnownAiro {
  name: string;
  host: string;
  port: number;
  httpPort: number | null;
  lastUsed: number;
}

const KNOWN_AIROS_KEY = 'airo.known-airos';

function tokenKey(host: string, port: number): string {
  return `airo.token.${encodeURIComponent(host)}.${port}`;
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

export async function getKnownAiros(): Promise<KnownAiro[]> {
  const raw = await SecureStore.getItemAsync(KNOWN_AIROS_KEY);
  if (!raw) return [];
  try {
    const value: unknown = JSON.parse(raw);
    if (!Array.isArray(value)) return [];
    return value.flatMap((entry) => {
      if (!entry || typeof entry !== 'object') return [];
      const airo = entry as Partial<KnownAiro>;
      if (typeof airo.name !== 'string' || typeof airo.host !== 'string' ||
        typeof airo.port !== 'number' || typeof airo.lastUsed !== 'number') return [];
      const savedHttpPort = airo.httpPort;
      const httpPort = savedHttpPort === null ? null
        : typeof savedHttpPort === 'number' && Number.isInteger(savedHttpPort) && savedHttpPort >= 1 && savedHttpPort <= 65535
          ? savedHttpPort
          : DEFAULT_HTTP_PORT;
      return [{ name: airo.name, host: airo.host, port: airo.port, httpPort, lastUsed: airo.lastUsed }];
    });
  } catch {
    return [];
  }
}

export async function rememberAiro(airo: KnownAiro): Promise<KnownAiro[]> {
  const current = await getKnownAiros();
  const previous = current.find((item) => item.host === airo.host && item.port === airo.port);
  const remaining = current.filter((item) => !(item.host === airo.host && item.port === airo.port));
  const next = [{ ...airo, name: previous?.name ?? airo.name }, ...remaining].slice(0, 20);
  await SecureStore.setItemAsync(KNOWN_AIROS_KEY, JSON.stringify(next));
  return next;
}

export async function renameAiro(host: string, port: number, name: string): Promise<KnownAiro[]> {
  const current = await getKnownAiros();
  const next = current.map((airo) => airo.host === host && airo.port === port ? { ...airo, name } : airo);
  await SecureStore.setItemAsync(KNOWN_AIROS_KEY, JSON.stringify(next));
  return next;
}

export async function forgetAiro(host: string, port: number): Promise<KnownAiro[]> {
  const current = await getKnownAiros();
  await SecureStore.deleteItemAsync(tokenKey(host, port));
  const next = current.filter((airo) => !(airo.host === host && airo.port === port));
  await SecureStore.setItemAsync(KNOWN_AIROS_KEY, JSON.stringify(next));
  return next;
}
