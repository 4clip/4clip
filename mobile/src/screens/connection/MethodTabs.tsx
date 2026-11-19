import { Pressable, Text, View } from 'react-native';
import { ptBR } from '../../i18n/pt-BR';
import type { Method } from './types';
import { styles } from './styles';

export function MethodTabs({ value, onChange }: { value: Method; onChange: (value: Method) => void }) {
  return (
    <View style={styles.methods} accessibilityRole="tablist">
      {(['network', 'qr', 'code', 'manual'] as const).map((method) => {
        const selected = value === method;
        return (
          <Pressable key={method} accessibilityRole="tab" accessibilityLabel={ptBR.connection.methods[method]} accessibilityState={{ selected }} onPress={() => onChange(method)} style={[styles.methodButton, selected && styles.methodButtonActive]}>
            <Text style={[styles.methodText, selected && styles.methodTextActive]}>{ptBR.connection.methods[method]}</Text>
          </Pressable>
        );
      })}
    </View>
  );
}
