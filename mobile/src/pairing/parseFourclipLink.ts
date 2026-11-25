export type PairLinkErrorCode = 'invalid_link' | 'missing_host' | 'invalid_host' | 'invalid_port' | 'missing_code' | 'invalid_code_format';

export type PairLinkResult =
  | { ok: true; target: { host: string; port: number; httpPort: number | null; code: string; name?: string } }
  | { ok: false; code: PairLinkErrorCode };

function validHostname(host: string): boolean {
  if (host.length === 0 || host.length > 253 || host.includes('..')) return false;
  const labels = host.split('.');
  return labels.every((label) =>
    label.length > 0 && label.length <= 63 &&
    /^[a-zA-Z0-9](?:[a-zA-Z0-9-]*[a-zA-Z0-9])?$/.test(label),
  );
}

function validIpv4(host: string): boolean {
  const octets = host.split('.');
  return octets.length === 4 && octets.every((octet) => {
    if (!/^\d{1,3}$/.test(octet)) return false;
    const value = Number(octet);
    return value >= 0 && value <= 255;
  });
}

function validIpv6(host: string): boolean {
  const unbracketed = host.startsWith('[') && host.endsWith(']') ? host.slice(1, -1) : host;
  if (!unbracketed.includes(':') || unbracketed.includes(':::')) return false;
  const compressedParts = unbracketed.split('::');
  if (compressedParts.length > 2) return false;
  const groups = compressedParts.length === 2
    ? [...(compressedParts[0] ? compressedParts[0].split(':') : []), ...(compressedParts[1] ? compressedParts[1].split(':') : [])]
    : unbracketed.split(':');
  if (groups.some((group) => !group)) return false;

  let groupCount = 0;
  for (const [index, group] of groups.entries()) {
    if (group.includes('.')) {
      if (index !== groups.length - 1 || !validIpv4(group)) return false;
      groupCount += 2;
    } else if (/^[0-9a-fA-F]{1,4}$/.test(group)) {
      groupCount += 1;
    } else {
      return false;
    }
  }
  return compressedParts.length === 2 ? groupCount < 8 : groupCount === 8;
}

export function isValidFourclipHost(host: string): boolean {
  if (host.includes('%') || /[\s/?#@]/.test(host)) return false;
  if (host.includes(':')) return validIpv6(host);
  if (/^[\d.]+$/.test(host)) return validIpv4(host);
  return validHostname(host);
}

export function parseFourclipPairLink(value: string): PairLinkResult {
  let url: URL;
  try {
    url = new URL(value.trim());
  } catch {
    return { ok: false, code: 'invalid_link' };
  }

  if (url.protocol !== 'fourclip:' || url.hostname !== 'pair' || (url.pathname !== '' && url.pathname !== '/') || url.username || url.password || url.hash) {
    return { ok: false, code: 'invalid_link' };
  }

  const hosts = url.searchParams.getAll('host');
  const codes = url.searchParams.getAll('code');
  const ports = url.searchParams.getAll('port');
  const names = url.searchParams.getAll('name');
  const httpPorts = url.searchParams.getAll('http');
  if (hosts.length === 0 || hosts[0].trim() === '') return { ok: false, code: 'missing_host' };
  if (hosts.length !== 1 || !isValidFourclipHost(hosts[0])) return { ok: false, code: 'invalid_host' };
  if (ports.length > 1) return { ok: false, code: 'invalid_port' };
  if (httpPorts.length > 1) return { ok: false, code: 'invalid_port' };

  const port = ports.length === 0 ? 4600 : Number(ports[0]);
  if (!Number.isInteger(port) || port < 1 || port > 65535 || ports.some((item) => !/^\d+$/.test(item))) {
    return { ok: false, code: 'invalid_port' };
  }

  const httpPort = httpPorts.length === 0 ? null : Number(httpPorts[0]);
  if (httpPorts.length && (httpPort === null || !Number.isInteger(httpPort) || httpPort < 1 || httpPort > 65535 || !/^\d+$/.test(httpPorts[0]))) {
    return { ok: false, code: 'invalid_port' };
  }

  if (codes.length === 0 || codes[0].trim() === '') return { ok: false, code: 'missing_code' };
  const code = codes[0].replace(/\s/g, '');
  if (codes.length !== 1 || !/^\d{6}$/.test(code)) return { ok: false, code: 'invalid_code_format' };
  if (names.length > 1) return { ok: false, code: 'invalid_link' };

  const name = names[0]?.trim();
  return {
    ok: true,
    target: { host: hosts[0], port, httpPort, code, ...(name ? { name } : {}) },
  };
}
