import { Pressable, StyleSheet, Text, View, type PressableProps, type ViewStyle } from 'react-native';
import { colors, radius, typography } from '../theme/tokens';

type Variant = 'primary' | 'secondary' | 'danger' | 'success' | 'quiet';

interface TButtonProps extends Omit<PressableProps, 'children'> {
  label: string;
  /** Segunda linha menor, abaixo do rótulo (ex.: a duração da transição). */
  detail?: string;
  variant?: Variant;
  icon?: React.ReactNode;
  compact?: boolean;
  style?: ViewStyle;
}

const buttonColors: Record<Variant, { backgroundColor: string; borderColor: string; color: string }> = {
  primary: { backgroundColor: colors.primary, borderColor: colors.primary, color: colors.white },
  secondary: { backgroundColor: colors.chip, borderColor: colors.borderStrong, color: colors.text },
  danger: { backgroundColor: colors.dangerBackground, borderColor: colors.dangerBorder, color: colors.danger },
  success: { backgroundColor: colors.successButton, borderColor: colors.successButtonBorder, color: colors.successButtonText },
  quiet: { backgroundColor: 'transparent', borderColor: 'transparent', color: colors.textSecondary },
};

export function TButton({ label, detail, variant = 'secondary', icon, compact = false, style, disabled, ...props }: TButtonProps) {
  const palette = buttonColors[variant];
  const { accessibilityLabel, accessibilityState, ...buttonProps } = props;
  return (
    <Pressable
      accessibilityRole="button"
      accessibilityLabel={accessibilityLabel || label}
      accessibilityState={{ ...accessibilityState, disabled: disabled ?? accessibilityState?.disabled }}
      disabled={disabled}
      style={({ pressed }) => [
        styles.base,
        compact && styles.compact,
        { backgroundColor: palette.backgroundColor, borderColor: palette.borderColor, opacity: disabled ? 0.45 : pressed ? 0.78 : 1 },
        style,
      ]}
      {...buttonProps}
    >
      {icon}
      {detail ? (
        <View style={styles.stack}>
          <Text style={[styles.label, { color: palette.color }, compact && styles.compactLabel]}>{label}</Text>
          <Text style={[styles.detail, { color: palette.color }]}>{detail}</Text>
        </View>
      ) : <Text style={[styles.label, { color: palette.color }, compact && styles.compactLabel]}>{label}</Text>}
    </Pressable>
  );
}

const styles = StyleSheet.create({
  base: {
    minHeight: 48,
    paddingHorizontal: 14,
    borderWidth: 1,
    borderRadius: radius.md,
    alignItems: 'center',
    justifyContent: 'center',
    flexDirection: 'row',
    gap: 8,
  },
  compact: { minHeight: 44, paddingHorizontal: 10 },
  label: { fontFamily: typography.semibold, fontSize: 14 },
  compactLabel: { fontSize: 12 },
  stack: { alignItems: 'center', gap: 3 },
  detail: { fontFamily: typography.mono, fontSize: 10, opacity: 0.85 },
});
