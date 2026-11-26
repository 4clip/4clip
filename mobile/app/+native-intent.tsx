import { systemPathFor } from '../src/pairing/pairLinkRoute';

export function redirectSystemPath({ path }: { path: string; initial: boolean }): string {
  return systemPathFor(path);
}
