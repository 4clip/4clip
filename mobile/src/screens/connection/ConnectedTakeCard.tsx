import { Text, View } from 'react-native';
import type { ConnectionStatus, Permission, TakeState, TakeTarget } from '../../api/protocol';
import { ptBR } from '../../i18n/pt-BR';
import { colors } from '../../theme/tokens';
import { Card } from '../../components/Card';
import { SectionLabel } from '../../components/ScreenShell';
import { Icon } from '../../components/Icon';
import { TButton } from '../../components/TButton';
import { styles } from './styles';

interface ConnectedTakeCardProps {
  status: ConnectionStatus;
  target: TakeTarget;
  state: TakeState;
  latency: number | null;
  permissions: Permission[];
  onDisconnect: () => void;
  onGoInputs: () => void;
}

export function ConnectedTakeCard({ status, target, state, latency, permissions, onDisconnect, onGoInputs }: ConnectedTakeCardProps) {
  return (
    <Card>
      <View style={styles.connectedHead}>
        <View style={styles.connectedIcon}><Icon name="computer" size={22} color={colors.success} /></View>
        <View style={styles.connectedName}>
          <Text numberOfLines={1} style={styles.takeName}>{state.computerName || target.name || target.host}</Text>
          <Text style={styles.address}>{target.host}:{target.port} · {ptBR.connection.latency(latency)}</Text>
        </View>
        {status === 'reconnecting' ? <Text style={styles.loadingText}>{ptBR.connection.reconnecting}</Text> : null}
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
        <TButton label={ptBR.connection.disconnect} variant="danger" onPress={onDisconnect} style={styles.disconnectButton} />
        <TButton label={ptBR.connection.goInputs} variant="primary" icon={<Icon name="forward" size={17} color={colors.white} />} onPress={onGoInputs} style={styles.goButton} />
      </View>
    </Card>
  );
}
