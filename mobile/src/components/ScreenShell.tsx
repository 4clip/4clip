import type { ReactNode } from 'react';
import { ScrollView, StyleSheet, Text, View, type ScrollViewProps, type ViewStyle } from 'react-native';
import { SafeAreaView } from 'react-native-safe-area-context';
import { useFourclipStore } from '../store/useFourclipStore';
import { t } from '../i18n';
import { colors, radius, spacing, typography } from '../theme/tokens';
import { Icon } from './Icon';

interface ScreenShellProps {
  title: string;
  children: ReactNode;
  contentContainerStyle?: ViewStyle;
  footerContent?: ReactNode;
  footerStyle?: ViewStyle;
  scrollViewProps?: Omit<ScrollViewProps, 'contentContainerStyle'>;
  scrollable?: boolean;
}

export function ScreenShell({ title, children, contentContainerStyle, footerContent, footerStyle, scrollViewProps, scrollable = true }: ScreenShellProps) {
  const status = useFourclipStore((store) => store.status);
  const target = useFourclipStore((store) => store.target);
  const state = useFourclipStore((store) => store.state);
  const latency = useFourclipStore((store) => store.latencyMs);
  const connected = status === 'connected';
  const statusText = status === 'connected' ? t.connection.connected
    : status === 'connecting' ? t.connection.connecting
      : status === 'pairing' ? t.connection.pairing
        : status === 'reconnecting' ? t.connection.reconnecting : t.connection.disconnected;
  const computer = state.host || target?.name || target?.host || t.connection.none;

  return (
    <SafeAreaView edges={['top']} style={styles.safeArea}>
      <View style={styles.header}>
        <View style={styles.logo}>
          <Icon name="computer" size={20} color={colors.text} />
          <View style={[styles.logoDot, { backgroundColor: connected ? colors.live : colors.textTertiary }]} />
        </View>
        <View style={styles.headerTitles}>
          <Text style={styles.title}>{title}</Text>
          <View style={styles.subtitleLine}>
            <View style={[styles.statusDot, { backgroundColor: connected ? colors.preview : status === 'reconnecting' ? colors.warning : colors.textTertiary }]} />
            <Text numberOfLines={1} style={styles.subtitle}>{computer}</Text>
            {latency !== null && connected ? <Text style={styles.latency}>{t.connection.latency(latency)}</Text> : null}
          </View>
          {state.project ? <Text numberOfLines={1} style={styles.projectSubtitle}>{state.project}</Text> : null}
        </View>
        <View style={[styles.statusPill, connected ? styles.connectedPill : status === 'reconnecting' ? styles.reconnectingPill : styles.disconnectedPill]} accessibilityLabel={t.accessibility.connectionStatus(statusText)}>
          <View style={[styles.statusDot, { backgroundColor: connected ? colors.success : status === 'reconnecting' ? colors.warning : colors.textTertiary }]} />
          <Text style={[styles.statusText, connected ? styles.connectedText : null]} numberOfLines={1}>{statusText}</Text>
        </View>
      </View>
      {scrollable ? (
        <ScrollView
          keyboardShouldPersistTaps="handled"
          contentContainerStyle={[styles.content, contentContainerStyle]}
          {...scrollViewProps}
        >
          {children}
        </ScrollView>
      ) : <View style={[styles.content, styles.fixedContent, contentContainerStyle]}>{children}</View>}
      {footerContent ? <View style={[styles.footer, footerStyle]}>{footerContent}</View> : null}
    </SafeAreaView>
  );
}

export function SectionLabel({ children }: { children: ReactNode }) {
  return <Text style={styles.sectionLabel}>{children}</Text>;
}

export function EmptyState({ title, body, icon = 'connection' }: { title: string; body: string; icon?: 'connection' | 'hymn' | 'audio' }) {
  return (
    <View style={styles.emptyState}>
      <View style={styles.emptyIcon}><Icon name={icon} size={24} color={colors.textSecondary} /></View>
      <Text style={styles.emptyTitle}>{title}</Text>
      <Text style={styles.emptyBody}>{body}</Text>
    </View>
  );
}

export function InlineAlert({ message, warning = false }: { message: string; warning?: boolean }) {
  return (
    <View accessibilityRole="alert" style={[styles.alert, warning ? styles.warningAlert : styles.errorAlert]}>
      <Icon name="warning" size={18} color={warning ? colors.warningText : colors.danger} />
      <Text style={[styles.alertText, warning ? styles.warningText : null]}>{message}</Text>
    </View>
  );
}

const styles = StyleSheet.create({
  safeArea: { flex: 1, backgroundColor: colors.background },
  header: { minHeight: 62, paddingHorizontal: spacing.lg, flexDirection: 'row', alignItems: 'center', gap: 10, borderBottomWidth: 1, borderBottomColor: colors.border, backgroundColor: colors.surface },
  logo: { width: 28, height: 28, alignItems: 'center', justifyContent: 'center' },
  logoDot: { position: 'absolute', width: 7, height: 7, borderRadius: 4, right: 2, bottom: 2, borderColor: colors.surface, borderWidth: 1 },
  headerTitles: { flex: 1, minWidth: 0, gap: 2 },
  title: { color: colors.text, fontFamily: typography.semibold, fontSize: 16 },
  subtitleLine: { flexDirection: 'row', alignItems: 'center', gap: 6 },
  subtitle: { maxWidth: 150, color: colors.textSecondary, fontFamily: typography.body, fontSize: 11 },
  projectSubtitle: { color: colors.textSecondary, fontFamily: typography.body, fontSize: 10 },
  latency: { color: colors.textSecondary, fontFamily: typography.mono, fontSize: 10 },
  statusPill: { minHeight: 28, paddingHorizontal: 8, borderRadius: radius.pill, borderWidth: 1, flexDirection: 'row', alignItems: 'center', gap: 5, maxWidth: 104 },
  connectedPill: { backgroundColor: colors.successBackground, borderColor: colors.successBorder },
  reconnectingPill: { backgroundColor: colors.warningBackground, borderColor: colors.warningBorder },
  disconnectedPill: { backgroundColor: colors.chip, borderColor: colors.borderStrong },
  statusDot: { width: 7, height: 7, borderRadius: 4 },
  statusText: { color: colors.textSecondary, fontFamily: typography.semibold, fontSize: 10 },
  connectedText: { color: colors.success },
  content: { padding: spacing.lg, gap: spacing.lg, flexGrow: 1 },
  footer: { paddingHorizontal: spacing.md, paddingVertical: spacing.sm, borderTopWidth: 1, borderTopColor: colors.border, backgroundColor: colors.background, gap: spacing.sm },
  fixedContent: { flex: 1 },
  sectionLabel: { color: colors.textSecondary, fontFamily: typography.bold, fontSize: 11, letterSpacing: 1.15 },
  emptyState: { minHeight: 208, alignItems: 'center', justifyContent: 'center', padding: spacing.xl, gap: spacing.sm, borderRadius: radius.lg, borderWidth: 1, borderColor: colors.border, backgroundColor: colors.surface, textAlign: 'center' },
  emptyIcon: { width: 48, height: 48, borderRadius: 14, backgroundColor: colors.chip, alignItems: 'center', justifyContent: 'center', marginBottom: 2 },
  emptyTitle: { color: colors.text, fontFamily: typography.semibold, fontSize: 16, textAlign: 'center' },
  emptyBody: { maxWidth: 300, color: colors.textSecondary, fontFamily: typography.body, fontSize: 13, lineHeight: 19, textAlign: 'center' },
  alert: { padding: spacing.md, borderRadius: radius.md, borderWidth: 1, flexDirection: 'row', alignItems: 'flex-start', gap: spacing.sm },
  errorAlert: { backgroundColor: colors.dangerBackground, borderColor: colors.dangerBorder },
  warningAlert: { backgroundColor: colors.warningBackground, borderColor: colors.warningBorder },
  alertText: { flex: 1, color: colors.danger, fontFamily: typography.medium, fontSize: 12, lineHeight: 17 },
  warningText: { color: colors.warningText },
});
