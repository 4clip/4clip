import { StyleSheet, Text, View } from 'react-native';
import type { Tally } from '../api/protocol';
import { ptBR } from '../i18n/pt-BR';
import { colors, radius, typography } from '../theme/tokens';

interface TallyBadgeProps {
  state: Tally;
}

export function TallyBadge({ state }: TallyBadgeProps) {
  const palette = state === 'program'
    ? { background: colors.liveLabel, dot: colors.live, label: ptBR.inputs.tally.program }
    : state === 'preview'
      ? { background: colors.previewLabel, dot: colors.preview, label: ptBR.inputs.tally.preview }
      : { background: colors.borderSubtle, dot: colors.textTertiary, label: ptBR.inputs.tally.off };
  return (
    <View style={[styles.badge, { backgroundColor: palette.background }]} accessibilityLabel={palette.label}>
      <View style={[styles.dot, { backgroundColor: palette.dot }]} />
      <Text style={styles.text}>{palette.label}</Text>
    </View>
  );
}

const styles = StyleSheet.create({
  badge: { minHeight: 23, paddingHorizontal: 8, borderRadius: radius.sm, flexDirection: 'row', alignItems: 'center', gap: 5 },
  dot: { width: 6, height: 6, borderRadius: 3 },
  text: { color: colors.white, fontFamily: typography.bold, fontSize: 9, letterSpacing: 0.6 },
});
