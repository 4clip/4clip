import { useMemo, useRef, useState } from 'react';
import { useCameraPermissions } from 'expo-camera';
import { useRouter } from 'expo-router';
import { Text, View } from 'react-native';
import { getToken, type KnownTake } from '../storage/takeStorage';
import { isValidTakeHost } from '../pairing/parseTakeLink';
import { useTakeStore } from '../store/useTakeStore';
import { ptBR } from '../i18n/pt-BR';
import { colors } from '../theme/tokens';
import { Card } from '../components/Card';
import { InlineAlert, ScreenShell, SectionLabel } from '../components/ScreenShell';
import { Icon } from '../components/Icon';
import { ConnectedTakeCard } from './connection/ConnectedTakeCard';
import { CodeTab } from './connection/CodeTab';
import { ManualTab } from './connection/ManualTab';
import { MethodTabs } from './connection/MethodTabs';
import { NetworkTab, type NetworkTake } from './connection/NetworkTab';
import { QrTab } from './connection/QrTab';
import type { Method } from './connection/types';
import { styles } from './connection/styles';

function translatedError(code: string | null, message: string | null): string | null {
  if (message) return message;
  if (!code) return null;
  const table = ptBR.connection.pairingErrors as Record<string, string>;
  return table[code] ?? ptBR.common.actionFailed;
}

export function ConnectionScreen() {
  const router = useRouter();
  const status = useTakeStore((store) => store.status);
  const target = useTakeStore((store) => store.target);
  const permissions = useTakeStore((store) => store.permissions);
  const state = useTakeStore((store) => store.state);
  const latency = useTakeStore((store) => store.latencyMs);
  const knownTakes = useTakeStore((store) => store.knownTakes);
  const discoveredTakes = useTakeStore((store) => store.discoveredTakes);
  const errorCode = useTakeStore((store) => store.errorCode);
  const errorMessage = useTakeStore((store) => store.errorMessage);
  const connect = useTakeStore((store) => store.connect);
  const connectByLink = useTakeStore((store) => store.connectByLink);
  const reconnectKnown = useTakeStore((store) => store.reconnectKnown);
  const disconnect = useTakeStore((store) => store.disconnect);
  const clearError = useTakeStore((store) => store.clearError);
  const [method, setMethod] = useState<Method>('network');
  const [host, setHost] = useState('');
  const [port, setPort] = useState('4600');
  const [code, setCode] = useState('');
  const [token, setToken] = useState('');
  const [localError, setLocalError] = useState<string | null>(null);
  const scannedLink = useRef<string | null>(null);
  const [cameraPermission, requestCameraPermission] = useCameraPermissions();
  const activeTake = !!target && (status === 'connected' || status === 'reconnecting');
  const error = translatedError(errorCode, errorMessage) ?? localError;
  const allTakes = useMemo(() => mergeTakes(discoveredTakes, knownTakes), [discoveredTakes, knownTakes]);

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
    if (!/^\d{6}$/.test(normalizedCode)) return setLocalError(ptBR.connection.pairingErrors.invalid_code_format);
    setLocalError(null);
    await connect({ ...address, name: host.trim(), pairingCode: normalizedCode });
  };

  const connectManual = async () => {
    const address = validAddress(host, port, setLocalError);
    if (!address) return;
    if (!token.trim()) return setLocalError(ptBR.connection.pairingErrors.missing_token);
    setLocalError(null);
    await connect({ ...address, token: token.trim() });
  };

  const selectTake = async (take: NetworkTake) => {
    if (take.discovered) {
      let savedToken: string | null;
      try { savedToken = await getToken(take.host, take.port) } catch { savedToken = null }
      if (!savedToken) {
        setHost(take.host);
        setPort(String(take.port));
        setMethod('code');
        setLocalError(null);
        return;
      }
    }
    await reconnectKnown(take);
  };

  const onCodeScanned = ({ data }: { data: string }) => {
    if (scannedLink.current === data || status === 'connecting' || status === 'pairing') return;
    scannedLink.current = data;
    void connectByLink(data);
    setLocalError(null);
  };

  return (
    <ScreenShell title={ptBR.connection.title} contentContainerStyle={styles.screenContent}>
      {error ? <InlineAlert message={error} /> : null}
      {activeTake && target ? <ConnectedTakeCard status={status} target={target} state={state} latency={latency} permissions={permissions} onDisconnect={disconnect} onGoInputs={() => router.navigate('/(tabs)')} /> : null}
      {!activeTake && status === 'disconnected' ? <DisconnectedCard /> : null}
      {status === 'connecting' || status === 'pairing' ? <ConnectingCard pairing={status === 'pairing'} /> : null}
      <View style={styles.connectSection}>
        <SectionLabel>{activeTake ? ptBR.connection.chooseAnother : ptBR.connection.chooseMethod}</SectionLabel>
        <MethodTabs value={method} onChange={updateMethod} />
        {method === 'network' ? <NetworkTab takes={allTakes} onSelect={(take) => void selectTake(take)} /> : null}
        {method === 'qr' ? <QrTab permission={cameraPermission} requestPermission={requestCameraPermission} onScanned={onCodeScanned} /> : null}
        {method === 'code' ? <CodeTab host={host} port={port} code={code} setHost={setHost} setPort={setPort} setCode={setCode} onConnect={() => void connectWithCode()} /> : null}
        {method === 'manual' ? <ManualTab host={host} port={port} token={token} setHost={setHost} setPort={setPort} setToken={setToken} onConnect={() => void connectManual()} /> : null}
      </View>
    </ScreenShell>
  );
}

function mergeTakes(discovered: { name: string; host: string; port: number }[], known: KnownTake[]): NetworkTake[] {
  const entries = new Map<string, NetworkTake>();
  for (const take of discovered) entries.set(`${take.host}:${take.port}`, { ...take, lastUsed: 0, discovered: true });
  for (const take of known) {
    const key = `${take.host}:${take.port}`;
    entries.set(key, { ...take, discovered: entries.get(key)?.discovered ?? false });
  }
  return [...entries.values()];
}

function validAddress(host: string, port: string, setError: (message: string | null) => void): { host: string; port: number } | null {
  const normalizedHost = host.trim();
  const normalizedPort = Number(port.trim());
  if (!normalizedHost || !isValidTakeHost(normalizedHost)) {
    setError(ptBR.connection.pairingErrors.invalid_host);
    return null;
  }
  if (!/^\d+$/.test(port.trim()) || !Number.isInteger(normalizedPort) || normalizedPort < 1 || normalizedPort > 65535) {
    setError(ptBR.connection.pairingErrors.invalid_port);
    return null;
  }
  return { host: normalizedHost, port: normalizedPort };
}

function DisconnectedCard() {
  return (
    <Card style={styles.disconnectedCard}>
      <View style={styles.disconnectedIcon}><Icon name="connection" size={22} color={colors.textSecondary} /></View>
      <View style={styles.disconnectedCopy}>
        <Text style={styles.takeName}>{ptBR.connection.none}</Text>
        <Text style={styles.helpText}>{ptBR.connection.disconnectedHint}</Text>
      </View>
    </Card>
  );
}

function ConnectingCard({ pairing }: { pairing: boolean }) {
  return (
    <Card style={styles.connectingCard}>
      <View style={styles.loadingDot} />
      <Text style={styles.loadingText}>{pairing ? ptBR.connection.pairing : ptBR.connection.connecting}</Text>
    </Card>
  );
}
