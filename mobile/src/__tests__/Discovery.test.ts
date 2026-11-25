import { mapDiscoveredFourclip } from '../discovery/Discovery';

describe('mapDiscoveredFourclip', () => {
  it('mapeia TXT name, versão e porta HTTP para um 4clip compatível', () => {
    expect(mapDiscoveredFourclip({
      name: '4clip._fourclip._tcp.local.', host: 'fourclip.local', port: 4600,
      txt: { name: 'MacBook da mídia', protocol: '1', version: '0.1.0', http: '4700' },
    })).toEqual({ name: 'MacBook da mídia', host: 'fourclip.local', port: 4600, httpPort: 4700, compatible: true });
  });

  it('mantém o serviço incompatível visível e sem assumir uma porta HTTP', () => {
    expect(mapDiscoveredFourclip({ name: '4clip', host: 'fourclip.local', port: 4600, txt: { name: '4clip', protocol: '2' } }))
      .toEqual({ name: '4clip', host: 'fourclip.local', port: 4600, httpPort: null, compatible: false });
  });

  it('ignora registros sem host ou porta', () => {
    expect(mapDiscoveredFourclip({ host: 'fourclip.local' })).toBeNull();
    expect(mapDiscoveredFourclip({ port: 4600 })).toBeNull();
  });
});
