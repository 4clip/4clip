import { useMemo, useRef, useState } from 'react';
import { useCameraPermissions } from 'expo-camera';
import { useRouter } from 'expo-router';
import { Text, View } from 'react-native';
import { DEFAULT_HTTP_PORT } from '../api/protocol';
import { getToken, type KnownFourclip } from '../storage/fourclipStorage';
import { isValidFourclipHost } from '../pairing/parseFourclipLink';
import { useFourclipStore } from '../store/useFourclipStore';
import { t } from '../i18n';
import { colors } from '../theme/tokens';
import { Card } from '../components/Card';
import { InlineAlert, ScreenShell, SectionLabel } from '../components/ScreenShell';
import { Icon } from '../components/Icon';
import { ConnectedFourclipCard } from './connection/ConnectedFourclipCard';
import { CodeTab } from './connection/CodeTab';
import { ManualTab } from './connection/ManualTab';
import { MethodTabs } from './connection/MethodTabs';
import { NetworkTab, type NetworkFourclip } from './connection/NetworkTab';
import { QrTab } from './connection/QrTab';
import type { Method } from './connection/types';
import { styles } from './connection/styles';

function translatedError(code: string | null, message: string | null): string | null {
  if (!code) return message;
  const localized = (t.errors as Record<string, string>)[code];
  return localized ?? message ?? t.common.actionFailed;
}

export function ConnectionScreen() {
  const router = useRouter();
  const status = useFourclipStore((store) => store.status);
  const target = useFourclipStore((store) => store.target);
  const permissions = useFourclipStore((store) => store.permissions);
  const state = useFourclipStore((store) => store.state);
  const latency = useFourclipStore((store) => store.latencyMs);
  const knownFourclips = useFourclipStore((store) => store.knownFourclips);
  const discoveredFourclips = useFourclipStore((store) => store.discoveredFourclips);
  const errorCode = useFourclipStore((store) => store.errorCode);
  const errorMessage = useFourclipStore((store) => store.errorMessage);
  const connect = useFourclipStore((store) => store.connect);
  const connectByLink = useFourclipStore((store) => store.connectByLink);
  const reconnectKnown = useFourclipStore((store) => store.reconnectKnown);
  const forgetKnownFourclip = useFourclipStore((store) => store.forgetKnownFourclip);
  const renameKnownFourclip = useFourclipStore((store) => store.renameKnownFourclip);
  const disconnect = useFourclipStore((store) => store.disconnect);
  const clearError = useFourclipStore((store) => store.clearError);
  const [method, setMethod] = useState<Method>('network');
  const [host, setHost] = useState('');
  const [port, setPort] = useState('4600');
  const [httpPort, setHttpPort] = useState(String(DEFAULT_HTTP_PORT));
  const [code, setCode] = useState('');
  const [token, setToken] = useState('');
  const [localError, setLocalError] = useState<string | null>(null);
  const scannedLink = useRef<string | null>(null);
  const [cameraPermission, requestCameraPermission] = useCameraPermissions();
  const activeFourclip = !!target && (status === 'connected' || status === 'reconnecting');
  const error = translatedError(errorCode, errorMessage) ?? localError;
  const allFourclips = useMemo(() => mergeFourclips(discoveredFourclips, knownFourclips), [discoveredFourclips, knownFourclips]);

  const updateMethod = (next: Method) => {
    if (next === 'qr') scannedLink.current = null;
    setMethod(next);
    setLocalError(null);
    clearError();
  };

  const connectWithCode = async () => {
    const address = validAddress(host, port, setLocalError);
    const normalizedCode = code.replace(/\s/g, '');
    if (!address) return;
    const parsedHttpPort = parseHttpPort(httpPort, setLocalError, false);
    if (parsedHttpPort === null) return;
    if (!/^\d{6}$/.test(normalizedCode)) return setLocalError(t.errors.invalid_code_format);
    setLocalError(null);
    await connect({ ...address, httpPort: parsedHttpPort, name: host.trim(), pairingCode: normalizedCode });
  };

  const connectManual = async () => {
    const address = validAddress(host, port, setLocalError);
    if (!address) return;
    const parsedHttpPort = parseHttpPort(httpPort, setLocalError);
    if (parsedHttpPort === null) return;
    if (!token.trim()) return setLocalError(t.errors.missing_token);
    setLocalError(null);
    await connect({ ...address, httpPort: parsedHttpPort, token: token.trim() });
  };

  const requestCamera = async () => {
    const permission = await requestCameraPermission();
    setLocalError(permission.granted ? null : t.errors.camera_denied);
  };

  const selectFourclip = async (fourclip: NetworkFourclip) => {
    if (fourclip.compatible === false) return;
    if (fourclip.discovered) {
      let savedToken: string | null;
      try { savedToken = await getToken(fourclip.host, fourclip.port) } catch { savedToken = null }
      if (!savedToken) {
        setHost(fourclip.host);
        setPort(String(fourclip.port));
        setHttpPort(fourclip.httpPort === null ? '' : String(fourclip.httpPort));
        setMethod('code');
        setLocalError(null);
        return;
      }
    }
    await reconnectKnown(fourclip);
  };

  const onCodeScanned = ({ data }: { data: string }) => {
    if (scannedLink.current === data || status === 'connecting' || status === 'pairing') return;
    scannedLink.current = data;
    void connectByLink(data);
    setLocalError(null);
  };

  return (
    <ScreenShell title={t.connection.title} contentContainerStyle={styles.screenContent}>
      {error ? <InlineAlert message={error} /> : null}
      {activeFourclip && target ? <ConnectedFourclipCard status={status} target={target} state={state} latency={latency} permissions={permissions} onDisconnect={disconnect} onGoInputs={() => router.navigate('/(tabs)')} /> : null}
      {!activeFourclip && status === 'disconnected' ? <DisconnectedCard /> : null}
      {status === 'connecting' || status === 'pairing' ? <ConnectingCard pairing={status === 'pairing'} /> : null}
      <View style={styles.connectSection}>
        <SectionLabel>{activeFourclip ? t.connection.chooseAnother : t.connection.chooseMethod}</SectionLabel>
        <MethodTabs value={method} onChange={updateMethod} />
        {method === 'network' ? <NetworkTab fourclips={allFourclips} onSelect={(fourclip) => void selectFourclip(fourclip)} onForget={(fourclip) => void forgetKnownFourclip(fourclip)} onRename={(fourclip, name) => void renameKnownFourclip(fourclip, name)} /> : null}
        {method === 'qr' ? <QrTab permission={cameraPermission} requestPermission={() => void requestCamera()} onScanned={onCodeScanned} /> : null}
        {method === 'code' ? <CodeTab host={host} port={port} code={code} setHost={setHost} setPort={setPort} setCode={setCode} onConnect={() => void connectWithCode()} /> : null}
        {method === 'manual' ? <ManualTab host={host} port={port} httpPort={httpPort} token={token} setHost={setHost} setPort={setPort} setHttpPort={setHttpPort} setToken={setToken} onConnect={() => void connectManual()} /> : null}
      </View>
    </ScreenShell>
  );
}

function mergeFourclips(discovered: { name: string; host: string; port: number; httpPort: number | null; compatible: boolean }[], known: KnownFourclip[]): NetworkFourclip[] {
  const entries = new Map<string, NetworkFourclip>();
  for (const fourclip of discovered) entries.set(`${fourclip.host}:${fourclip.port}`, { ...fourclip, lastUsed: 0, discovered: true, known: false });
  for (const fourclip of known) {
    const key = `${fourclip.host}:${fourclip.port}`;
    const discoveredFourclip = entries.get(key);
    entries.set(key, {
      ...fourclip,
      ...(discoveredFourclip ? {
        host: discoveredFourclip.host,
        port: discoveredFourclip.port,
        httpPort: discoveredFourclip.httpPort,
        compatible: discoveredFourclip.compatible,
      } : {}),
      discovered: Boolean(discoveredFourclip),
      known: true,
    });
  }
  return [...entries.values()];
}

function validAddress(host: string, port: string, setError: (message: string | null) => void): { host: string; port: number } | null {
  const normalizedHost = host.trim();
  const normalizedPort = Number(port.trim());
  if (!normalizedHost || !isValidFourclipHost(normalizedHost)) {
    setError(t.errors.invalid_host);
    return null;
  }
  if (!/^\d+$/.test(port.trim()) || !Number.isInteger(normalizedPort) || normalizedPort < 1 || normalizedPort > 65535) {
    setError(t.errors.invalid_port);
    return null;
  }
  return { host: normalizedHost, port: normalizedPort };
}

function parseHttpPort(value: string, setError: (message: string | null) => void, useDefault = true): number | null {
  const normalized = value.trim();
  if (!normalized) return useDefault ? DEFAULT_HTTP_PORT : null;
  const port = Number(normalized);
  if (!/^\d+$/.test(normalized) || !Number.isInteger(port) || port < 1 || port > 65535) {
    setError(t.errors.invalid_port);
    return null;
  }
  return port;
}

function DisconnectedCard() {
  return (
    <Card style={styles.disconnectedCard}>
      <View style={styles.disconnectedIcon}><Icon name="connection" size={22} color={colors.textSecondary} /></View>
      <View style={styles.disconnectedCopy}>
        <Text style={styles.fourclipName}>{t.connection.none}</Text>
        <Text style={styles.helpText}>{t.connection.disconnectedHint}</Text>
      </View>
    </Card>
  );
}

function ConnectingCard({ pairing }: { pairing: boolean }) {
  return (
    <Card style={styles.connectingCard}>
      <View style={styles.loadingDot} />
      <Text style={styles.loadingText}>{pairing ? t.connection.pairing : t.connection.connecting}</Text>
    </Card>
  );
}
