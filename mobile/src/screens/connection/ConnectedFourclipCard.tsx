import { Text, View } from 'react-native';
import type { ConnectionStatus, Permission, FourclipState, FourclipTarget } from '../../api/protocol';
import { t } from '../../i18n';
import { colors } from '../../theme/tokens';
import { Card } from '../../components/Card';
import { SectionLabel } from '../../components/ScreenShell';
import { Icon } from '../../components/Icon';
import { TButton } from '../../components/TButton';
import { styles } from './styles';

interface ConnectedFourclipCardProps {
  status: ConnectionStatus;
  target: FourclipTarget;
  state: FourclipState;
  latency: number | null;
  permissions: Permission[];
  onDisconnect: () => void;
  onGoInputs: () => void;
}

export function ConnectedFourclipCard({ status, target, state, latency, permissions, onDisconnect, onGoInputs }: ConnectedFourclipCardProps) {
  return (
    <Card>
      <View style={styles.connectedHead}>
        <View style={styles.connectedIcon}><Icon name="computer" size={22} color={colors.success} /></View>
        <View style={styles.connectedName}>
          <Text numberOfLines={1} style={styles.fourclipName}>{state.host || target.name || target.host}</Text>
          <Text style={styles.address}>{target.host}:{target.port} · {t.connection.latency(latency)}</Text>
        </View>
        {status === 'reconnecting' ? <Text style={styles.loadingText}>{t.connection.reconnecting}</Text> : null}
      </View>
      {state.project ? <View style={styles.projectTag}><Text style={styles.projectLabel}>{t.connection.project}</Text><Text numberOfLines={1} style={styles.project}>{state.project}</Text></View> : null}
      <View style={styles.permissionSection}>
        <SectionLabel>{t.connection.permissionsTitle}</SectionLabel>
        <View style={styles.permissionList}>
          {(['read', 'inputs', 'audio', 'broadcast'] as const).map((permission) => {
            const allowed = permissions.includes(permission);
            const label = t.connection.permissions[permission];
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
                  {allowed ? t.connection.permissionOn : t.connection.permissionOff}
                </Text>
              </View>
            );
          })}
        </View>
        <Text style={styles.helpText}>{t.connection.noBroadcastHint}</Text>
      </View>
      <View style={styles.actions}>
        <TButton label={t.connection.disconnect} variant="danger" onPress={onDisconnect} style={styles.disconnectButton} />
        <TButton label={t.connection.goInputs} variant="primary" icon={<Icon name="forward" size={17} color={colors.white} />} onPress={onGoInputs} style={styles.goButton} />
      </View>
    </Card>
  );
}
