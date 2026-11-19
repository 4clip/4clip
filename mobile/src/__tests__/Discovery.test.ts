import { mapDiscoveredTake } from '../discovery/Discovery';

describe('mapDiscoveredTake', () => {
  it('mapeia TXT name, versão e porta HTTP para um Take compatível', () => {
    expect(mapDiscoveredTake({
      name: 'Take._take._tcp.local.', host: 'take.local', port: 4600,
      txt: { name: 'MacBook da mídia', protocol: '1', version: '0.1.0', http: '4700' },
    })).toEqual({ name: 'MacBook da mídia', host: 'take.local', port: 4600, httpPort: 4700, compatible: true });
  });

  it('mantém o serviço incompatível visível e sem assumir uma porta HTTP', () => {
    expect(mapDiscoveredTake({ name: 'Take', host: 'take.local', port: 4600, txt: { name: 'Take', protocol: '2' } }))
      .toEqual({ name: 'Take', host: 'take.local', port: 4600, httpPort: null, compatible: false });
  });

  it('ignora registros sem host ou porta', () => {
    expect(mapDiscoveredTake({ host: 'take.local' })).toBeNull();
    expect(mapDiscoveredTake({ port: 4600 })).toBeNull();
  });
});
