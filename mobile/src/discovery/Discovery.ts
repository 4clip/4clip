export interface DiscoveredFourclip {
  name: string;
  host: string;
  port: number;
  httpPort: number | null;
  compatible: boolean;
}

export interface ZeroconfService {
  name?: string;
  host?: string;
  port?: number;
  txt?: Record<string, string | number | null | undefined>;
}

export function mapDiscoveredFourclip(service: ZeroconfService): DiscoveredFourclip | null {
  if (!service.host || !service.port) return null;
  const txt = service.txt ?? {};
  const protocol = String(txt.protocol ?? '');
  const rawHttpPort = txt.http == null ? null : Number(txt.http);
  const httpPort = rawHttpPort !== null && Number.isInteger(rawHttpPort) && rawHttpPort >= 1 && rawHttpPort <= 65535
    ? rawHttpPort
    : null;
  return {
    name: String(txt.name || service.name || service.host),
    host: service.host,
    port: service.port,
    httpPort,
    compatible: protocol === '1',
  };
}

export interface Discovery {
  start(onChange: (fourclips: DiscoveredFourclip[]) => void, onError?: (error: Error) => void): void;
  stop(): void;
}

export class EmptyDiscovery implements Discovery {
  start(onChange: (fourclips: DiscoveredFourclip[]) => void): void {
    onChange([]);
  }

  stop(): void {}
}

interface ZeroconfInstance {
  on(event: string, listener: (...args: unknown[]) => void): void;
  removeAllListeners(): void;
  scan(type: string, protocol: string, domain: string): void;
  stop(): void;
}

interface ZeroconfConstructor {
  new (): ZeroconfInstance;
}

export class MdnsDiscovery implements Discovery {
  private instance: ZeroconfInstance | null = null;
  private readonly fourclips = new Map<string, DiscoveredFourclip>();

  start(onChange: (fourclips: DiscoveredFourclip[]) => void, onError?: (error: Error) => void): void {
    this.stop();
    try {
      const loaded = require('react-native-zeroconf') as { default?: ZeroconfConstructor } | ZeroconfConstructor;
      const Zeroconf = typeof loaded === 'function' ? loaded : loaded.default;
      if (!Zeroconf) throw new Error('Módulo de descoberta indisponível.');
      const instance = new Zeroconf();
      this.instance = instance;
      instance.on('resolved', (raw) => {
        const fourclip = mapDiscoveredFourclip(raw as ZeroconfService);
        if (!fourclip) return;
        this.fourclips.set(`${fourclip.host}:${fourclip.port}`, fourclip);
        onChange([...this.fourclips.values()]);
      });
      instance.on('remove', (raw) => {
        const service = raw as { host?: string; port?: number };
        if (!service.host || !service.port) return;
        this.fourclips.delete(`${service.host}:${service.port}`);
        onChange([...this.fourclips.values()]);
      });
      instance.on('error', (raw) => {
        onError?.(raw instanceof Error ? raw : new Error(String(raw)));
      });
      instance.scan('fourclip', 'tcp', 'local.');
    } catch (error) {
      this.instance = null;
      onError?.(error instanceof Error ? error : new Error(String(error)));
      onChange([]);
    }
  }

  stop(): void {
    if (!this.instance) return;
    this.instance.removeAllListeners();
    this.instance.stop();
    this.instance = null;
    this.fourclips.clear();
  }
}

export function createDiscovery(): Discovery {
  return new MdnsDiscovery();
}

declare const require: (moduleName: string) => unknown;
