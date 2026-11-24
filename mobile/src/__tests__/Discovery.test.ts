import { mapDiscoveredAiro } from '../discovery/Discovery';

describe('mapDiscoveredAiro', () => {
  it('mapeia TXT name, versão e porta HTTP para um Airo compatível', () => {
    expect(mapDiscoveredAiro({
      name: 'Airo._airo._tcp.local.', host: 'airo.local', port: 4600,
      txt: { name: 'MacBook da mídia', protocol: '1', version: '0.1.0', http: '4700' },
    })).toEqual({ name: 'MacBook da mídia', host: 'airo.local', port: 4600, httpPort: 4700, compatible: true });
  });

  it('mantém o serviço incompatível visível e sem assumir uma porta HTTP', () => {
    expect(mapDiscoveredAiro({ name: 'Airo', host: 'airo.local', port: 4600, txt: { name: 'Airo', protocol: '2' } }))
      .toEqual({ name: 'Airo', host: 'airo.local', port: 4600, httpPort: null, compatible: false });
  });

  it('ignora registros sem host ou porta', () => {
    expect(mapDiscoveredAiro({ host: 'airo.local' })).toBeNull();
    expect(mapDiscoveredAiro({ port: 4600 })).toBeNull();
  });
});
