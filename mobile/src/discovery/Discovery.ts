export interface DiscoveredTake {
  name: string;
  host: string;
  port: number;
}

export interface Discovery {
  start(onChange: (takes: DiscoveredTake[]) => void, onError?: (error: Error) => void): void;
  stop(): void;
}

export class EmptyDiscovery implements Discovery {
  start(onChange: (takes: DiscoveredTake[]) => void): void {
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
  private readonly takes = new Map<string, DiscoveredTake>();

  start(onChange: (takes: DiscoveredTake[]) => void, onError?: (error: Error) => void): void {
    this.stop();
    try {
      const loaded = require('react-native-zeroconf') as { default?: ZeroconfConstructor } | ZeroconfConstructor;
      const Zeroconf = typeof loaded === 'function' ? loaded : loaded.default;
      if (!Zeroconf) throw new Error('Módulo de descoberta indisponível.');
      const instance = new Zeroconf();
      this.instance = instance;
      instance.on('resolved', (raw) => {
        const service = raw as { name?: string; host?: string; port?: number; txt?: Record<string, string> };
        if (!service.host || !service.port) return;
        const txt = service.txt ?? {};
        const take: DiscoveredTake = {
          name: txt.name || service.name || service.host,
          host: service.host,
          port: service.port,
        };
        this.takes.set(`${take.host}:${take.port}`, take);
        onChange([...this.takes.values()]);
      });
      instance.on('remove', (raw) => {
        const service = raw as { host?: string; port?: number };
        if (!service.host || !service.port) return;
        this.takes.delete(`${service.host}:${service.port}`);
        onChange([...this.takes.values()]);
      });
      instance.on('error', (raw) => {
        onError?.(raw instanceof Error ? raw : new Error(String(raw)));
      });
      instance.scan('take', 'tcp', 'local.');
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
    this.takes.clear();
  }
}

export function createDiscovery(): Discovery {
  return new MdnsDiscovery();
}

declare const require: (moduleName: string) => unknown;
