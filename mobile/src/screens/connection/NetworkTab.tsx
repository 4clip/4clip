import { Pressable, Text, View } from 'react-native';
import type { KnownTake } from '../../storage/takeStorage';
import { ptBR } from '../../i18n/pt-BR';
import { colors } from '../../theme/tokens';
import { EmptyState } from '../../components/ScreenShell';
import { Icon } from '../../components/Icon';
import { styles } from './styles';

export type NetworkTake = KnownTake & { discovered?: boolean };

export function NetworkTab({ takes, onSelect }: { takes: NetworkTake[]; onSelect: (take: NetworkTake) => void }) {
  return (
    <View style={styles.networkList}>
      <View style={styles.networkStatus}>
        <Icon name="refresh" size={15} color={colors.textSecondary} />
        <Text style={styles.helpText}>{ptBR.connection.networkSearching}</Text>
      </View>
      {takes.length ? takes.map((take) => {
        const key = `${take.host}:${take.port}`;
        return (
          <Pressable key={key} accessibilityRole="button" accessibilityLabel={`${take.name}, ${take.host}`} accessibilityState={{ disabled: false }} onPress={() => onSelect(take)} style={styles.takeRow}>
            <View style={styles.takeRowIcon}><Icon name="computer" size={21} color={colors.textButton} /></View>
            <View style={styles.takeRowText}>
              <Text style={styles.takeName} numberOfLines={1}>{take.name || ptBR.connection.noKnownTake}</Text>
              <Text style={styles.address}>{take.host}:{take.port}</Text>
              <Text style={styles.takeNote}>{take.discovered ? ptBR.connection.foundOnNetwork : new Date(take.lastUsed).toLocaleDateString('pt-BR')}</Text>
            </View>
            <View style={styles.connectTag}><Text style={styles.connectTagText}>{take.discovered ? ptBR.connection.connectTake : ptBR.connection.usedTake}</Text></View>
          </Pressable>
        );
      }) : <EmptyState title={ptBR.connection.networkEmpty} body={ptBR.connection.networkHint} />}
      <Text style={styles.helpText}>{ptBR.connection.networkHint}</Text>
    </View>
  );
}
