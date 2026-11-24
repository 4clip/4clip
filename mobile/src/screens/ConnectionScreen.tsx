import { useMemo, useRef, useState } from 'react';
import { useCameraPermissions } from 'expo-camera';
import { useRouter } from 'expo-router';
import { Text, View } from 'react-native';
import { DEFAULT_HTTP_PORT } from '../api/protocol';
import { getToken, type KnownAiro } from '../storage/airoStorage';
import { isValidAiroHost } from '../pairing/parseAiroLink';
import { useAiroStore } from '../store/useAiroStore';
import { t } from '../i18n';
import { colors } from '../theme/tokens';
import { Card } from '../components/Card';
import { InlineAlert, ScreenShell, SectionLabel } from '../components/ScreenShell';
import { Icon } from '../components/Icon';
import { ConnectedAiroCard } from './connection/ConnectedAiroCard';
import { CodeTab } from './connection/CodeTab';
import { ManualTab } from './connection/ManualTab';
import { MethodTabs } from './connection/MethodTabs';
import { NetworkTab, type NetworkAiro } from './connection/NetworkTab';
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
  const status = useAiroStore((store) => store.status);
  const target = useAiroStore((store) => store.target);
  const permissions = useAiroStore((store) => store.permissions);
  const state = useAiroStore((store) => store.state);
  const latency = useAiroStore((store) => store.latencyMs);
  const knownAiros = useAiroStore((store) => store.knownAiros);
  const discoveredAiros = useAiroStore((store) => store.discoveredAiros);
  const errorCode = useAiroStore((store) => store.errorCode);
  const errorMessage = useAiroStore((store) => store.errorMessage);
  const connect = useAiroStore((store) => store.connect);
  const connectByLink = useAiroStore((store) => store.connectByLink);
  const reconnectKnown = useAiroStore((store) => store.reconnectKnown);
  const forgetKnownAiro = useAiroStore((store) => store.forgetKnownAiro);
  const renameKnownAiro = useAiroStore((store) => store.renameKnownAiro);
  const disconnect = useAiroStore((store) => store.disconnect);
  const clearError = useAiroStore((store) => store.clearError);
  const [method, setMethod] = useState<Method>('network');
  const [host, setHost] = useState('');
  const [port, setPort] = useState('4600');
  const [httpPort, setHttpPort] = useState(String(DEFAULT_HTTP_PORT));
  const [code, setCode] = useState('');
  const [token, setToken] = useState('');
  const [localError, setLocalError] = useState<string | null>(null);
  const scannedLink = useRef<string | null>(null);
  const [cameraPermission, requestCameraPermission] = useCameraPermissions();
  const activeAiro = !!target && (status === 'connected' || status === 'reconnecting');
  const error = translatedError(errorCode, errorMessage) ?? localError;
  const allAiros = useMemo(() => mergeAiros(discoveredAiros, knownAiros), [discoveredAiros, knownAiros]);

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

  const selectAiro = async (airo: NetworkAiro) => {
    if (airo.compatible === false) return;
    if (airo.discovered) {
      let savedToken: string | null;
      try { savedToken = await getToken(airo.host, airo.port) } catch { savedToken = null }
      if (!savedToken) {
        setHost(airo.host);
        setPort(String(airo.port));
        setHttpPort(airo.httpPort === null ? '' : String(airo.httpPort));
        setMethod('code');
        setLocalError(null);
        return;
      }
    }
    await reconnectKnown(airo);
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
      {activeAiro && target ? <ConnectedAiroCard status={status} target={target} state={state} latency={latency} permissions={permissions} onDisconnect={disconnect} onGoInputs={() => router.navigate('/(tabs)')} /> : null}
      {!activeAiro && status === 'disconnected' ? <DisconnectedCard /> : null}
      {status === 'connecting' || status === 'pairing' ? <ConnectingCard pairing={status === 'pairing'} /> : null}
      <View style={styles.connectSection}>
        <SectionLabel>{activeAiro ? t.connection.chooseAnother : t.connection.chooseMethod}</SectionLabel>
        <MethodTabs value={method} onChange={updateMethod} />
        {method === 'network' ? <NetworkTab airos={allAiros} onSelect={(airo) => void selectAiro(airo)} onForget={(airo) => void forgetKnownAiro(airo)} onRename={(airo, name) => void renameKnownAiro(airo, name)} /> : null}
        {method === 'qr' ? <QrTab permission={cameraPermission} requestPermission={() => void requestCamera()} onScanned={onCodeScanned} /> : null}
        {method === 'code' ? <CodeTab host={host} port={port} code={code} setHost={setHost} setPort={setPort} setCode={setCode} onConnect={() => void connectWithCode()} /> : null}
        {method === 'manual' ? <ManualTab host={host} port={port} httpPort={httpPort} token={token} setHost={setHost} setPort={setPort} setHttpPort={setHttpPort} setToken={setToken} onConnect={() => void connectManual()} /> : null}
      </View>
    </ScreenShell>
  );
}

function mergeAiros(discovered: { name: string; host: string; port: number; httpPort: number | null; compatible: boolean }[], known: KnownAiro[]): NetworkAiro[] {
  const entries = new Map<string, NetworkAiro>();
  for (const airo of discovered) entries.set(`${airo.host}:${airo.port}`, { ...airo, lastUsed: 0, discovered: true, known: false });
  for (const airo of known) {
    const key = `${airo.host}:${airo.port}`;
    const discoveredAiro = entries.get(key);
    entries.set(key, {
      ...airo,
      ...(discoveredAiro ? {
        host: discoveredAiro.host,
        port: discoveredAiro.port,
        httpPort: discoveredAiro.httpPort,
        compatible: discoveredAiro.compatible,
      } : {}),
      discovered: Boolean(discoveredAiro),
      known: true,
    });
  }
  return [...entries.values()];
}

function validAddress(host: string, port: string, setError: (message: string | null) => void): { host: string; port: number } | null {
  const normalizedHost = host.trim();
  const normalizedPort = Number(port.trim());
  if (!normalizedHost || !isValidAiroHost(normalizedHost)) {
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
        <Text style={styles.airoName}>{t.connection.none}</Text>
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
