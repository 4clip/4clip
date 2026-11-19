import { Text, TextInput, View } from 'react-native';
import { t } from '../../i18n';
import { colors } from '../../theme/tokens';
import { styles } from './styles';

interface AddressFieldsProps {
  host: string;
  port: string;
  setHost: (value: string) => void;
  setPort: (value: string) => void;
}

export function AddressFields({ host, port, setHost, setPort }: AddressFieldsProps) {
  return (
    <View style={styles.addressFields}>
      <View style={styles.hostField}>
        <Text style={styles.fieldLabel}>{t.connection.host}</Text>
        <TextInput accessibilityLabel={t.connection.host} value={host} onChangeText={setHost} autoCapitalize="none" autoCorrect={false} keyboardType="url" placeholder={t.connection.placeholders.host} placeholderTextColor={colors.textTertiary} style={styles.textInput} />
      </View>
      <View style={styles.portField}>
        <Text style={styles.fieldLabel}>{t.connection.port}</Text>
        <TextInput accessibilityLabel={t.connection.port} value={port} onChangeText={(value) => setPort(value.replace(/\D/g, '').slice(0, 5))} keyboardType="number-pad" placeholder={t.connection.placeholders.port} placeholderTextColor={colors.textTertiary} style={styles.textInput} />
      </View>
    </View>
  );
}
