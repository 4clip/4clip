import { Text, TextInput } from 'react-native';
import { ptBR } from '../../i18n/pt-BR';
import { colors } from '../../theme/tokens';
import { Card } from '../../components/Card';
import { TButton } from '../../components/TButton';
import { AddressFields } from './AddressFields';
import { styles } from './styles';

interface ManualTabProps {
  host: string;
  port: string;
  token: string;
  setHost: (value: string) => void;
  setPort: (value: string) => void;
  setToken: (value: string) => void;
  onConnect: () => void;
}

export function ManualTab({ host, port, token, setHost, setPort, setToken, onConnect }: ManualTabProps) {
  return (
    <Card>
      <AddressFields host={host} port={port} setHost={setHost} setPort={setPort} />
      <Text style={styles.helpText}>{ptBR.connection.portHint}</Text>
      <Text style={styles.fieldLabel}>{ptBR.connection.token}</Text>
      <TextInput accessibilityLabel={ptBR.connection.token} accessibilityState={{ disabled: false }} value={token} onChangeText={setToken} placeholder={ptBR.connection.placeholders.token} placeholderTextColor={colors.textTertiary} autoCapitalize="none" autoCorrect={false} secureTextEntry style={styles.textInput} />
      <Text style={styles.helpText}>{ptBR.connection.tokenHint}</Text>
      <TButton label={ptBR.connection.connectManual} variant="primary" onPress={onConnect} />
    </Card>
  );
}
