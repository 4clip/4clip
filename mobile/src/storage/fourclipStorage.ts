import * as SecureStore from 'expo-secure-store';
import { DEFAULT_HTTP_PORT } from '../api/protocol';

export interface KnownFourclip {
  name: string;
  host: string;
  port: number;
  httpPort: number | null;
  lastUsed: number;
}

const KNOWN_FOURCLIPS_KEY = 'fourclip.known-fourclips';

function tokenKey(host: string, port: number): string {
  return `fourclip.token.${encodeURIComponent(host)}.${port}`;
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

export async function getKnownFourclips(): Promise<KnownFourclip[]> {
  const raw = await SecureStore.getItemAsync(KNOWN_FOURCLIPS_KEY);
  if (!raw) return [];
  try {
    const value: unknown = JSON.parse(raw);
    if (!Array.isArray(value)) return [];
    return value.flatMap((entry) => {
      if (!entry || typeof entry !== 'object') return [];
      const fourclip = entry as Partial<KnownFourclip>;
      if (typeof fourclip.name !== 'string' || typeof fourclip.host !== 'string' ||
        typeof fourclip.port !== 'number' || typeof fourclip.lastUsed !== 'number') return [];
      const savedHttpPort = fourclip.httpPort;
      const httpPort = savedHttpPort === null ? null
        : typeof savedHttpPort === 'number' && Number.isInteger(savedHttpPort) && savedHttpPort >= 1 && savedHttpPort <= 65535
          ? savedHttpPort
          : DEFAULT_HTTP_PORT;
      return [{ name: fourclip.name, host: fourclip.host, port: fourclip.port, httpPort, lastUsed: fourclip.lastUsed }];
    });
  } catch {
    return [];
  }
}

export async function rememberFourclip(fourclip: KnownFourclip): Promise<KnownFourclip[]> {
  const current = await getKnownFourclips();
  const previous = current.find((item) => item.host === fourclip.host && item.port === fourclip.port);
  const remaining = current.filter((item) => !(item.host === fourclip.host && item.port === fourclip.port));
  const next = [{ ...fourclip, name: previous?.name ?? fourclip.name }, ...remaining].slice(0, 20);
  await SecureStore.setItemAsync(KNOWN_FOURCLIPS_KEY, JSON.stringify(next));
  return next;
}

export async function renameFourclip(host: string, port: number, name: string): Promise<KnownFourclip[]> {
  const current = await getKnownFourclips();
  const next = current.map((fourclip) => fourclip.host === host && fourclip.port === port ? { ...fourclip, name } : fourclip);
  await SecureStore.setItemAsync(KNOWN_FOURCLIPS_KEY, JSON.stringify(next));
  return next;
}

export async function forgetFourclip(host: string, port: number): Promise<KnownFourclip[]> {
  const current = await getKnownFourclips();
  await SecureStore.deleteItemAsync(tokenKey(host, port));
  const next = current.filter((fourclip) => !(fourclip.host === host && fourclip.port === port));
  await SecureStore.setItemAsync(KNOWN_FOURCLIPS_KEY, JSON.stringify(next));
  return next;
}
