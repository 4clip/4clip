import { useState } from 'react';
import { Pressable, Text, TextInput, View } from 'react-native';
import { t } from '../../i18n';
import { colors } from '../../theme/tokens';
import { Card } from '../../components/Card';
import { TButton } from '../../components/TButton';
import { AddressFields } from './AddressFields';
import { styles } from './styles';

interface ManualTabProps {
  host: string;
  port: string;
  httpPort: string;
  token: string;
  setHost: (value: string) => void;
  setPort: (value: string) => void;
  setHttpPort: (value: string) => void;
  setToken: (value: string) => void;
  onConnect: () => void;
}

export function ManualTab({ host, port, httpPort, token, setHost, setPort, setHttpPort, setToken, onConnect }: ManualTabProps) {
  const [advanced, setAdvanced] = useState(false);
  return (
    <Card>
      <AddressFields host={host} port={port} setHost={setHost} setPort={setPort} />
      <Text style={styles.helpText}>{t.connection.portHint}</Text>
      <Text style={styles.fieldLabel}>{t.connection.token}</Text>
      <TextInput accessibilityLabel={t.connection.token} accessibilityState={{ disabled: false }} value={token} onChangeText={setToken} placeholder={t.connection.placeholders.token} placeholderTextColor={colors.textTertiary} autoCapitalize="none" autoCorrect={false} secureTextEntry style={styles.textInput} />
      <Text style={styles.helpText}>{t.connection.tokenHint}</Text>
      <Pressable accessibilityRole="button" accessibilityState={{ selected: advanced }} onPress={() => setAdvanced((value) => !value)} style={styles.advancedToggle}>
        <Text style={styles.advancedLabel}>{t.connection.advanced}</Text>
      </Pressable>
      {advanced ? <View style={styles.advancedFields}>
        <Text style={styles.fieldLabel}>{t.connection.httpPort}</Text>
        <TextInput accessibilityLabel={t.connection.httpPort} value={httpPort} onChangeText={(value) => setHttpPort(value.replace(/\D/g, '').slice(0, 5))} keyboardType="number-pad" placeholder={t.connection.placeholders.httpPort} placeholderTextColor={colors.textTertiary} style={styles.textInput} />
        <Text style={styles.helpText}>{t.connection.httpPortHint}</Text>
      </View> : null}
      <TButton label={t.connection.connectManual} variant="primary" onPress={onConnect} />
    </Card>
  );
}
