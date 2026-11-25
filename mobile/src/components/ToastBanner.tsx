import { Pressable, StyleSheet, Text, View } from 'react-native';
import { useFourclipStore } from '../store/useFourclipStore';
import { colors, radius, spacing, typography } from '../theme/tokens';
import { Icon } from './Icon';
import { t } from '../i18n';

export function ToastBanner() {
  const toast = useFourclipStore((store) => store.toast);
  const dismiss = useFourclipStore((store) => store.dismissToast);
  if (!toast) return null;
  return (
    <View pointerEvents="box-none" style={styles.container}>
      <View accessibilityRole="alert" style={styles.toast}>
        <Icon name="warning" size={18} color={colors.warningText} />
        <Text style={styles.message}>{toast.message}</Text>
        <Pressable onPress={dismiss} accessibilityRole="button" accessibilityLabel={t.common.close} hitSlop={8} style={styles.close}>
          <Icon name="close" size={16} color={colors.textSecondary} />
        </Pressable>
      </View>
    </View>
  );
}

const styles = StyleSheet.create({
  container: { position: 'absolute', left: spacing.lg, right: spacing.lg, bottom: 82, zIndex: 20 },
  toast: { minHeight: 48, paddingHorizontal: spacing.md, paddingVertical: spacing.sm, borderWidth: 1, borderColor: colors.warningBorder, borderRadius: radius.md, backgroundColor: colors.warningBackground, flexDirection: 'row', alignItems: 'center', gap: spacing.sm, elevation: 6 },
  message: { flex: 1, color: colors.warningText, fontFamily: typography.medium, fontSize: 12, lineHeight: 17 },
  close: { width: 32, height: 32, alignItems: 'center', justifyContent: 'center' },
});
