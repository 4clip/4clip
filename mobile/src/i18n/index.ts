import { getLocales } from 'expo-localization';
import { en } from './en';
import { ptBR } from './pt-BR';
import type { TranslationShape } from './types';

export const knownErrorCodes = [
  'invalid_code', 'code_expired', 'too_many_attempts', 'pairing_failed', 'token_invalid',
  'client_limit', 'operator_disconnected', 'ping_timeout', 'protocol_bug', 'connection_failed',
  'network_error', 'missing_token', 'invalid_link', 'missing_host', 'invalid_host', 'invalid_port',
  'missing_code', 'invalid_code_format', 'hello_failed', 'token_save_failed', 'send_failed',
  'forbidden', 'timeout', 'mdns_unavailable', 'camera_denied', 'storage_failed',
  'not_available',
] as const;

export type { AppErrorCode } from './types';

export function selectTranslations(languageCode: string | null | undefined): TranslationShape {
  return languageCode?.toLowerCase().split('-')[0] === 'en' ? en : ptBR;
}

function getDeviceLanguageTag(): string {
  try {
    return getLocales()[0]?.languageTag ?? 'pt-BR';
  } catch {
    return 'pt-BR';
  }
}

export const languageTag = getDeviceLanguageTag();
export const t = selectTranslations(languageTag);
