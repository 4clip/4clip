import { Text, TextInput } from 'react-native';
import { ptBR } from '../../i18n/pt-BR';
import { colors } from '../../theme/tokens';
import { Card } from '../../components/Card';
import { TButton } from '../../components/TButton';
import { AddressFields } from './AddressFields';
import { styles } from './styles';

interface CodeTabProps {
  host: string;
  port: string;
  code: string;
  setHost: (value: string) => void;
  setPort: (value: string) => void;
  setCode: (value: string) => void;
  onConnect: () => void;
}

export function CodeTab({ host, port, code, setHost, setPort, setCode, onConnect }: CodeTabProps) {
  return (
    <Card>
      <Text style={styles.bodyText}>{ptBR.connection.codeHelp}</Text>
      <AddressFields host={host} port={port} setHost={setHost} setPort={setPort} />
      <TextInput accessibilityLabel={ptBR.connection.codeField} accessibilityState={{ disabled: false }} value={code} onChangeText={(value) => setCode(value.replace(/\D/g, '').slice(0, 6))} maxLength={6} keyboardType="number-pad" placeholder={ptBR.connection.placeholders.code} placeholderTextColor={colors.textTertiary} style={styles.codeInput} textContentType="oneTimeCode" />
      <TButton label={ptBR.connection.connectCode} variant="primary" onPress={onConnect} />
    </Card>
  );
}
