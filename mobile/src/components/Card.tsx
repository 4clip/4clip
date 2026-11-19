import { StyleSheet, View, type ViewProps } from 'react-native';
import { colors, radius, spacing } from '../theme/tokens';

export function Card({ style, ...props }: ViewProps) {
  return <View style={[styles.card, style]} {...props} />;
}

export function SectionTitle({ children, style, ...props }: ViewProps) {
  return <View style={[styles.section, style]} {...props}>{children}</View>;
}

const styles = StyleSheet.create({
  card: {
    padding: spacing.lg,
    backgroundColor: colors.surface,
    borderColor: colors.border,
    borderWidth: 1,
    borderRadius: radius.lg,
    gap: spacing.md,
  },
  section: { gap: spacing.sm },
});
