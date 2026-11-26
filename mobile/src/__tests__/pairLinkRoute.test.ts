import { isPairLink, systemPathFor } from '../pairing/pairLinkRoute';

describe('pairLinkRoute', () => {
  it('reconhece o link de pareamento com duas ou três barras', () => {
    expect(isPairLink('fourclip://pair?host=127.0.0.1&port=4600&code=123456')).toBe(true);
    expect(isPairLink('fourclip:///pair?host=127.0.0.1')).toBe(true);
    expect(isPairLink('fourclip://pair')).toBe(true);
    expect(isPairLink('fourclip://pairing')).toBe(false);
    expect(isPairLink('https://4clip.io/pair')).toBe(false);
  });

  it('manda o link de pareamento para a aba Conexão e deixa os outros como estão', () => {
    expect(systemPathFor('fourclip://pair?host=127.0.0.1&code=123456')).toBe('/connection');
    expect(systemPathFor('/hymnal')).toBe('/hymnal');
  });
});
