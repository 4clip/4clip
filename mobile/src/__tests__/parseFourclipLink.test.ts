import { isValidFourclipHost, parseFourclipPairLink } from '../pairing/parseFourclipLink';

describe('parseFourclipPairLink', () => {
  it('lê IPv4, porta, código com espaços e nome codificado', () => {
    expect(parseFourclipPairLink('fourclip://pair?host=192.168.0.10&port=4600&code=482%20913&name=MacBook%20da%20m%C3%ADdia&http=4700')).toEqual({
      ok: true,
      target: { host: '192.168.0.10', port: 4600, httpPort: 4700, code: '482913', name: 'MacBook da mídia' },
    });
  });

  it('usa a porta padrão e aceita nome simples e IPv6', () => {
    expect(parseFourclipPairLink('fourclip://pair?host=fourclip.local&code=123456')).toEqual({ ok: true, target: { host: 'fourclip.local', port: 4600, httpPort: null, code: '123456' } });
    expect(parseFourclipPairLink('fourclip://pair?host=%5B2001%3Adb8%3A%3A1%5D&code=123456')).toEqual({ ok: true, target: { host: '[2001:db8::1]', port: 4600, httpPort: null, code: '123456' } });
    expect(isValidFourclipHost('::ffff:192.0.2.1')).toBe(true);
  });

  it.each([
    ['', 'invalid_link'],
    ['https://pair?host=192.168.0.10&code=123456', 'invalid_link'],
    ['fourclip://pair?code=123456', 'missing_host'],
    ['fourclip://pair?host=256.168.0.10&code=123456', 'invalid_host'],
    ['fourclip://pair?host=bad_host&code=123456', 'invalid_host'],
    ['fourclip://pair?host=fourclip.local&port=0&code=123456', 'invalid_port'],
    ['fourclip://pair?host=fourclip.local&port=65536&code=123456', 'invalid_port'],
    ['fourclip://pair?host=fourclip.local&code=123456&http=0', 'invalid_port'],
    ['fourclip://pair?host=fourclip.local&code=123456&http=4601&http=4700', 'invalid_port'],
    ['fourclip://pair?host=fourclip.local&code=', 'missing_code'],
    ['fourclip://pair?host=fourclip.local&code=12345', 'invalid_code_format'],
    ['fourclip://pair?host=fourclip.local&code=123456&code=654321', 'invalid_code_format'],
    ['fourclip://pair?host=1%3A2%3A3&code=123456', 'invalid_host'],
  ])('recusa link inválido com código %s', (url, code) => {
    expect(parseFourclipPairLink(url)).toEqual({ ok: false, code });
  });

  it('valida host IPv4, IPv6 e nome simples', () => {
    expect(isValidFourclipHost('10.0.0.12')).toBe(true);
    expect(isValidFourclipHost('::1')).toBe(true);
    expect(isValidFourclipHost('2001:db8::8')).toBe(true);
    expect(isValidFourclipHost('pc-da-midia.local')).toBe(true);
    expect(isValidFourclipHost('1:2:3')).toBe(false);
    expect(isValidFourclipHost('1:2:3:4:5:6:7:8:9')).toBe(false);
    expect(isValidFourclipHost(':::')).toBe(false);
  });
});
