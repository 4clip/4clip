import { useMemo, useRef, useState } from 'react';
import { CameraView, useCameraPermissions } from 'expo-camera';
import { useRouter } from 'expo-router';
import { Pressable, StyleSheet, Text, TextInput, View } from 'react-native';
import { getToken, type KnownTake } from '../storage/takeStorage';
import { isValidTakeHost } from '../pairing/parseTakeLink';
import { useTakeStore } from '../store/useTakeStore';
import { ptBR } from '../i18n/pt-BR';
import { colors, radius, spacing, typography } from '../theme/tokens';
import { Card } from '../components/Card';
import { EmptyState, InlineAlert, ScreenShell, SectionLabel } from '../components/ScreenShell';
import { Icon } from '../components/Icon';
import { TButton } from '../components/TButton';

type Method = 'network' | 'qr' | 'code' | 'manual';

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
  const allTakes = useMemo(() => {
    const entries = new Map<string, KnownTake & { discovered?: boolean }>();
    for (const take of discoveredTakes) entries.set(`${take.host}:${take.port}`, { ...take, lastUsed: 0, discovered: true });
    for (const take of knownTakes) entries.set(`${take.host}:${take.port}`, take);
    return [...entries.values()];
  }, [discoveredTakes, knownTakes]);

  const updateMethod = (next: Method) => {
    setMethod(next);
    setLocalError(null);
    clearError();
  };

  const validAddress = (): { host: string; port: number } | null => {
    const normalizedHost = host.trim();
    const normalizedPort = Number(port.trim());
    if (!normalizedHost || !isValidTakeHost(normalizedHost)) {
      setLocalError(ptBR.connection.pairingErrors.invalid_host);
      return null;
    }
    if (!/^\d+$/.test(port.trim()) || !Number.isInteger(normalizedPort) || normalizedPort < 1 || normalizedPort > 65535) {
      setLocalError(ptBR.connection.pairingErrors.invalid_port);
      return null;
    }
    return { host: normalizedHost, port: normalizedPort };
  };

  const connectWithCode = async () => {
    const address = validAddress();
    const normalizedCode = code.replace(/\s/g, '');
    if (!address) return;
    if (!/^\d{6}$/.test(normalizedCode)) {
      setLocalError(ptBR.connection.pairingErrors.invalid_code_format);
      return;
    }
    setLocalError(null);
    await connect({ ...address, name: host.trim(), pairingCode: normalizedCode });
  };

  const connectManual = async () => {
    const address = validAddress();
    if (!address) return;
    if (!token.trim()) {
      setLocalError(ptBR.connection.pairingErrors.missing_token);
      return;
    }
    setLocalError(null);
    await connect({ ...address, token: token.trim() });
  };

  const selectTake = async (take: KnownTake & { discovered?: boolean }) => {
    if (take.discovered) {
      const savedToken = await getToken(take.host, take.port);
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
      {activeTake ? (
        <Card>
          <View style={styles.connectedHead}>
            <View style={styles.connectedIcon}><Icon name="computer" size={22} color={colors.success} /></View>
            <View style={styles.connectedName}>
              <Text numberOfLines={1} style={styles.takeName}>{state.computerName || target.name || target.host}</Text>
              <Text style={styles.address}>{target.host}:{target.port} · {ptBR.connection.latency(latency)}</Text>
            </View>
          </View>
          {state.projectName ? <View style={styles.projectTag}><Text style={styles.projectLabel}>{ptBR.connection.project}</Text><Text numberOfLines={1} style={styles.projectName}>{state.projectName}</Text></View> : null}
          <View style={styles.permissionSection}>
            <SectionLabel>{ptBR.connection.permissionsTitle}</SectionLabel>
            <View style={styles.permissionList}>
              {(['read', 'inputs', 'audio', 'broadcast'] as const).map((permission) => {
                const allowed = permissions.includes(permission);
                const label = ptBR.connection.permissions[permission];
                return (
                  <View key={permission} style={styles.permissionRow}>
                    <View style={[styles.permissionIcon, allowed ? styles.allowedIcon : styles.deniedIcon]}>
                      <Icon name={allowed ? 'check' : 'close'} size={14} color={allowed ? colors.success : colors.textTertiary} />
                    </View>
                    <View style={styles.permissionCopy}>
                      <Text style={[styles.permissionTitle, !allowed && styles.permissionDisabled]}>{label.title}</Text>
                      <Text style={styles.permissionDetail}>{label.detail}</Text>
                    </View>
                    <Text style={[styles.permissionStatus, allowed ? styles.allowedText : styles.deniedText]}>
                      {allowed ? ptBR.connection.permissionOn : ptBR.connection.permissionOff}
                    </Text>
                  </View>
                );
              })}
            </View>
            <Text style={styles.helpText}>{ptBR.connection.noBroadcastHint}</Text>
          </View>
          <View style={styles.actions}>
            <TButton label={ptBR.connection.disconnect} variant="danger" onPress={disconnect} style={styles.disconnectButton} />
            <TButton label={ptBR.connection.goInputs} variant="primary" icon={<Icon name="forward" size={17} color={colors.white} />} onPress={() => router.navigate('/(tabs)')} style={styles.goButton} />
          </View>
        </Card>
      ) : null}

      {!activeTake && status === 'disconnected' ? (
        <Card style={styles.disconnectedCard}>
          <View style={styles.disconnectedIcon}><Icon name="connection" size={22} color={colors.textSecondary} /></View>
          <View style={styles.disconnectedCopy}>
            <Text style={styles.takeName}>{ptBR.connection.none}</Text>
            <Text style={styles.helpText}>{ptBR.connection.networkHint}</Text>
          </View>
        </Card>
      ) : null}

      {status === 'connecting' || status === 'pairing' ? (
        <Card style={styles.connectingCard}>
          <View style={styles.loadingDot} />
          <Text style={styles.loadingText}>{status === 'pairing' ? ptBR.connection.pairing : ptBR.connection.connecting}</Text>
        </Card>
      ) : null}

      <View style={styles.connectSection}>
        <SectionLabel>{ptBR.connection.chooseMethod}</SectionLabel>
        <View style={styles.methods} accessibilityRole="tablist">
          {(['network', 'qr', 'code', 'manual'] as const).map((value) => {
            const active = method === value;
            return (
              <Pressable
                key={value}
                accessibilityRole="tab"
                accessibilityState={{ selected: active }}
                onPress={() => updateMethod(value)}
                style={[styles.methodButton, active && styles.methodButtonActive]}
              >
                <Text style={[styles.methodText, active && styles.methodTextActive]}>{ptBR.connection.methods[value]}</Text>
              </Pressable>
            );
          })}
        </View>

        {method === 'network' ? (
          <View style={styles.networkList}>
            <View style={styles.networkStatus}>
              <Icon name="refresh" size={15} color={colors.textSecondary} />
              <Text style={styles.helpText}>{ptBR.connection.networkSearching}</Text>
            </View>
            {allTakes.length ? allTakes.map((take) => {
              const key = `${take.host}:${take.port}`;
              return (
                <Pressable key={key} accessibilityRole="button" accessibilityLabel={`${take.name}, ${take.host}`} onPress={() => void selectTake(take)} style={styles.takeRow}>
                  <View style={styles.takeRowIcon}><Icon name="computer" size={21} color={colors.textButton} /></View>
                  <View style={styles.takeRowText}>
                    <Text style={styles.takeName} numberOfLines={1}>{take.name || ptBR.connection.noKnownTake}</Text>
                    <Text style={styles.address}>{take.host}:{take.port}</Text>
              <Text style={styles.takeNote}>{take.discovered ? ptBR.connection.foundOnNetwork : new Date(take.lastUsed).toLocaleDateString('pt-BR')}</Text>
                  </View>
                  <View style={styles.connectTag}><Text style={styles.connectTagText}>{take.discovered ? ptBR.connection.methods.code : ptBR.connection.connected}</Text></View>
                </Pressable>
              );
            }) : <EmptyState title={ptBR.connection.networkEmpty} body={ptBR.connection.networkHint} />}
            <Text style={styles.helpText}>{ptBR.connection.networkHint}</Text>
          </View>
        ) : null}

        {method === 'qr' ? (
          <Card style={styles.qrCard}>
            {cameraPermission?.granted ? (
              <View style={styles.cameraFrame}>
                <CameraView
                  style={StyleSheet.absoluteFill}
                  facing="back"
                  barcodeScannerSettings={{ barcodeTypes: ['qr'] }}
                  onBarcodeScanned={onCodeScanned}
                />
                <View pointerEvents="none" style={styles.scanFrame}>
                  <View style={[styles.corner, styles.cornerTL]} /><View style={[styles.corner, styles.cornerTR]} />
                  <View style={[styles.corner, styles.cornerBL]} /><View style={[styles.corner, styles.cornerBR]} />
                </View>
              </View>
            ) : (
              <View style={styles.cameraPlaceholder}>
                <Icon name="qr" size={38} color={colors.textSecondary} />
                <Text style={styles.qrHelp}>{ptBR.connection.qrPermission}</Text>
                <TButton label={ptBR.connection.grantCamera} variant="primary" onPress={() => void requestCameraPermission()} />
              </View>
            )}
            <Text style={styles.qrHelp}>{ptBR.connection.qrAim}</Text>
          </Card>
        ) : null}

        {method === 'code' ? (
          <Card>
            <Text style={styles.bodyText}>{ptBR.connection.codeHelp}</Text>
            <AddressFields host={host} port={port} setHost={setHost} setPort={setPort} />
            <TextInput
              accessibilityLabel={ptBR.connection.codeField}
              value={code}
              onChangeText={(value) => setCode(value.replace(/\D/g, '').slice(0, 6))}
              maxLength={6}
              keyboardType="number-pad"
              placeholder={ptBR.connection.placeholders.code}
              placeholderTextColor={colors.textTertiary}
              style={styles.codeInput}
              textContentType="oneTimeCode"
            />
            <TButton label={ptBR.connection.connectCode} variant="primary" onPress={() => void connectWithCode()} />
          </Card>
        ) : null}

        {method === 'manual' ? (
          <Card>
            <AddressFields host={host} port={port} setHost={setHost} setPort={setPort} />
            <Text style={styles.helpText}>{ptBR.connection.portHint}</Text>
            <Text style={styles.fieldLabel}>{ptBR.connection.token}</Text>
            <TextInput
              accessibilityLabel={ptBR.connection.token}
              value={token}
              onChangeText={setToken}
              placeholder={ptBR.connection.placeholders.token}
              placeholderTextColor={colors.textTertiary}
              autoCapitalize="none"
              autoCorrect={false}
              secureTextEntry
              style={styles.textInput}
            />
            <Text style={styles.helpText}>{ptBR.connection.tokenHint}</Text>
            <TButton label={ptBR.connection.connectManual} variant="primary" onPress={() => void connectManual()} />
          </Card>
        ) : null}
      </View>
    </ScreenShell>
  );
}

function AddressFields({ host, port, setHost, setPort }: { host: string; port: string; setHost: (value: string) => void; setPort: (value: string) => void }) {
  return (
    <View style={styles.addressFields}>
      <View style={styles.hostField}>
        <Text style={styles.fieldLabel}>{ptBR.connection.host}</Text>
        <TextInput
          accessibilityLabel={ptBR.connection.host}
          value={host}
          onChangeText={setHost}
          autoCapitalize="none"
          autoCorrect={false}
          keyboardType="url"
          placeholder={ptBR.connection.placeholders.host}
          placeholderTextColor={colors.textTertiary}
          style={styles.textInput}
        />
      </View>
      <View style={styles.portField}>
        <Text style={styles.fieldLabel}>{ptBR.connection.port}</Text>
        <TextInput
          accessibilityLabel={ptBR.connection.port}
          value={port}
          onChangeText={(value) => setPort(value.replace(/\D/g, '').slice(0, 5))}
          keyboardType="number-pad"
          placeholder={ptBR.connection.placeholders.port}
          placeholderTextColor={colors.textTertiary}
          style={styles.textInput}
        />
      </View>
    </View>
  );
}

const styles = StyleSheet.create({
  screenContent: { paddingBottom: spacing.xxl },
  connectedHead: { flexDirection: 'row', alignItems: 'center', gap: 12 },
  connectedIcon: { width: 44, height: 44, borderRadius: 10, backgroundColor: colors.successBackground, alignItems: 'center', justifyContent: 'center' },
  connectedName: { flex: 1, minWidth: 0, gap: 3 },
  takeName: { color: colors.text, fontFamily: typography.semibold, fontSize: 14 },
  projectTag: { minHeight: 32, paddingHorizontal: 8, borderRadius: 6, backgroundColor: colors.surfaceRaised, flexDirection: 'row', alignItems: 'center', gap: 5, alignSelf: 'flex-start' },
  projectLabel: { color: colors.textSecondary, fontFamily: typography.body, fontSize: 11 },
  projectName: { maxWidth: 220, color: colors.text, fontFamily: typography.medium, fontSize: 11 },
  address: { color: colors.textSecondary, fontFamily: typography.mono, fontSize: 11 },
  permissionSection: { gap: spacing.sm },
  permissionList: { overflow: 'hidden', borderRadius: radius.md, borderWidth: 1, borderColor: colors.borderSubtle, backgroundColor: colors.surfaceRaised },
  permissionRow: { minHeight: 60, paddingHorizontal: 10, borderTopWidth: 1, borderTopColor: colors.border, flexDirection: 'row', alignItems: 'center', gap: 10 },
  permissionIcon: { width: 24, height: 24, borderRadius: 12, alignItems: 'center', justifyContent: 'center' },
  allowedIcon: { backgroundColor: colors.successBackground },
  deniedIcon: { backgroundColor: colors.border },
  permissionCopy: { flex: 1, minWidth: 0, gap: 2 },
  permissionTitle: { color: colors.text, fontFamily: typography.medium, fontSize: 12 },
  permissionDisabled: { color: colors.textSecondary },
  permissionDetail: { color: colors.textSecondary, fontFamily: typography.body, fontSize: 11 },
  permissionStatus: { fontFamily: typography.semibold, fontSize: 10 },
  allowedText: { color: colors.success },
  deniedText: { color: colors.textSecondary },
  helpText: { color: colors.textSecondary, fontFamily: typography.body, fontSize: 12, lineHeight: 17 },
  actions: { flexDirection: 'row', gap: 8 },
  disconnectButton: { flex: 0.9 },
  goButton: { flex: 1.1 },
  disconnectedCard: { flexDirection: 'row', alignItems: 'center', gap: 12 },
  disconnectedIcon: { width: 44, height: 44, borderRadius: 10, backgroundColor: colors.chip, alignItems: 'center', justifyContent: 'center' },
  disconnectedCopy: { flex: 1, gap: 4 },
  connectingCard: { minHeight: 52, flexDirection: 'row', alignItems: 'center', gap: 10 },
  loadingDot: { width: 9, height: 9, borderRadius: 5, backgroundColor: colors.accent },
  loadingText: { color: colors.accentText, fontFamily: typography.semibold, fontSize: 13 },
  connectSection: { gap: spacing.md },
  methods: { padding: 4, borderRadius: 10, borderWidth: 1, borderColor: colors.border, backgroundColor: colors.surface, flexDirection: 'row', gap: 3 },
  methodButton: { flex: 1, minHeight: 44, alignItems: 'center', justifyContent: 'center', borderRadius: 7, paddingHorizontal: 2 },
  methodButtonActive: { backgroundColor: colors.selected, borderWidth: 1, borderColor: colors.accent },
  methodText: { color: colors.textSecondary, fontFamily: typography.semibold, fontSize: 11 },
  methodTextActive: { color: colors.accentStrong },
  networkList: { gap: spacing.sm },
  networkStatus: { flexDirection: 'row', alignItems: 'center', gap: spacing.sm },
  takeRow: { minHeight: 72, padding: 10, borderRadius: radius.md, borderWidth: 1, borderColor: colors.border, backgroundColor: colors.surface, flexDirection: 'row', alignItems: 'center', gap: 10 },
  takeRowIcon: { width: 40, height: 40, borderRadius: 9, backgroundColor: colors.chip, alignItems: 'center', justifyContent: 'center' },
  takeRowText: { flex: 1, minWidth: 0, gap: 2 },
  takeNote: { color: colors.textSecondary, fontFamily: typography.body, fontSize: 10 },
  connectTag: { paddingHorizontal: 8, minHeight: 28, borderRadius: radius.pill, backgroundColor: colors.chip, alignItems: 'center', justifyContent: 'center' },
  connectTagText: { color: colors.accentText, fontFamily: typography.semibold, fontSize: 10 },
  qrCard: { alignItems: 'center' },
  cameraFrame: { width: '100%', aspectRatio: 1, maxHeight: 310, overflow: 'hidden', borderRadius: 14, borderWidth: 1, borderColor: colors.border, backgroundColor: colors.cameraBackground, alignItems: 'center', justifyContent: 'center' },
  cameraPlaceholder: { width: '100%', aspectRatio: 1, maxHeight: 310, alignItems: 'center', justifyContent: 'center', gap: 14, padding: spacing.xl, borderRadius: 14, borderWidth: 1, borderColor: colors.border, backgroundColor: colors.cameraBackground },
  scanFrame: { width: 200, height: 200 },
  corner: { position: 'absolute', width: 36, height: 36, borderColor: colors.accentText },
  cornerTL: { top: 0, left: 0, borderTopWidth: 4, borderLeftWidth: 4, borderTopLeftRadius: 10 },
  cornerTR: { top: 0, right: 0, borderTopWidth: 4, borderRightWidth: 4, borderTopRightRadius: 10 },
  cornerBL: { bottom: 0, left: 0, borderBottomWidth: 4, borderLeftWidth: 4, borderBottomLeftRadius: 10 },
  cornerBR: { bottom: 0, right: 0, borderBottomWidth: 4, borderRightWidth: 4, borderBottomRightRadius: 10 },
  qrHelp: { color: colors.textSecondary, fontFamily: typography.body, fontSize: 12, lineHeight: 18, textAlign: 'center' },
  bodyText: { color: colors.text, fontFamily: typography.body, fontSize: 13, lineHeight: 19 },
  addressFields: { flexDirection: 'row', gap: 10 },
  hostField: { flex: 1, gap: 6 },
  portField: { width: 96, gap: 6 },
  fieldLabel: { color: colors.text, fontFamily: typography.semibold, fontSize: 12 },
  textInput: { minHeight: 48, paddingHorizontal: 12, borderRadius: radius.md, borderWidth: 1, borderColor: colors.borderStrong, backgroundColor: colors.input, color: colors.text, fontFamily: typography.mono, fontSize: 13 },
  codeInput: { minHeight: 64, borderRadius: radius.md, borderWidth: 1, borderColor: colors.borderStrong, backgroundColor: colors.input, color: colors.text, fontFamily: typography.mono, fontSize: 26, fontWeight: '600', letterSpacing: 11, textAlign: 'center' },
});
