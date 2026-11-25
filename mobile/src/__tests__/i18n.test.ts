/* eslint-disable import/first */
jest.mock('expo-localization', () => ({ getLocales: () => [{ languageTag: 'pt-BR', languageCode: 'pt' }] }));

import { en } from '../i18n/en';
import { knownErrorCodes, selectTranslations } from '../i18n';
import { ptBR } from '../i18n/pt-BR';

function keyPaths(value: unknown, prefix = ''): string[] {
  if (!value || typeof value !== 'object' || Array.isArray(value)) return [prefix];
  return Object.entries(value).flatMap(([key, child]) => keyPaths(child, prefix ? `${prefix}.${key}` : key));
}

describe('i18n', () => {
  it('mantém as mesmas chaves em português e inglês', () => {
    expect(keyPaths(en).sort()).toEqual(keyPaths(ptBR).sort());
  });

  it('tem texto para cada código de erro conhecido nos dois idiomas', () => {
    for (const code of knownErrorCodes) {
      expect(typeof ptBR.errors[code]).toBe('string');
      expect(ptBR.errors[code].length).toBeGreaterThan(0);
      expect(typeof en.errors[code]).toBe('string');
      expect(en.errors[code].length).toBeGreaterThan(0);
    }
    expect(Object.keys(ptBR.errors).sort()).toEqual([...knownErrorCodes].sort());
    expect(Object.keys(en.errors).sort()).toEqual([...knownErrorCodes].sort());
  });

  it('seleciona inglês para dispositivos em inglês e usa pt-BR como padrão', () => {
    expect(selectTranslations('en-US').app.name).toBe('4clip Remoto');
    expect(selectTranslations('pt-BR').app.name).toBe('4clip Remoto');
    expect(selectTranslations(undefined).app.name).toBe('4clip Remoto');
  });
});
