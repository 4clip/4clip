import { StyleSheet, Text, View } from 'react-native';
import { useTakeStore } from '../store/useTakeStore';
import { ptBR } from '../i18n/pt-BR';
import { colors, spacing, typography } from '../theme/tokens';
import { Card } from '../components/Card';
import { EmptyState, InlineAlert, ScreenShell, SectionLabel } from '../components/ScreenShell';
import { Icon } from '../components/Icon';
import { TButton } from '../components/TButton';

export function HymnalScreen() {
  const hymn = useTakeStore((store) => store.state.hymn);
  const status = useTakeStore((store) => store.status);
  const presentation = hymn?.presentation === 'main' ? ptBR.hymnal.mainPresentation : hymn?.presentation ?? '';

  return (
    <ScreenShell title={ptBR.hymnal.title} contentContainerStyle={styles.screenContent}>
      {status !== 'connected' ? <InlineAlert message={status === 'reconnecting' ? ptBR.connection.reconnecting : ptBR.common.connectionRequired} warning={status === 'reconnecting'} /> : null}
      {hymn ? (
        <>
          <View style={styles.headerText}>
            <SectionLabel>{ptBR.hymnal.current}</SectionLabel>
            <Text style={styles.hymnTitle}>{hymn.title || ptBR.hymnal.hymnNumber(hymn.number)}</Text>
            <Text style={styles.hymnMeta}>{hymn.hymnal} · {ptBR.hymnal.presentation(presentation)}</Text>
          </View>
          <Card style={styles.hymnCard}>
            <View style={styles.hymnCardHeader}>
              <Text style={styles.stanzaTag}>{hymn.chorus ? ptBR.hymnal.chorus : ptBR.hymnal.stanza(hymn.stanza, hymn.stanzas)}</Text>
              <Text style={styles.hymnNumber}>{hymn.number}</Text>
            </View>
            <Text accessibilityLabel={ptBR.hymnal.letter} style={styles.lyricText}>{hymn.text}</Text>
          </Card>
          <View style={styles.actionsSection}>
            <SectionLabel>{ptBR.hymnal.availableLater}</SectionLabel>
            <Text style={styles.actionHelp}>{ptBR.hymnal.unavailableAction}</Text>
            <View style={styles.disabledActions}>
              {/* Aguarda API do Meu Hinário */}
              <TButton label={ptBR.hymnal.skipStanza} variant="secondary" disabled accessibilityState={{ disabled: true }} icon={<Icon name="forward" size={16} color={colors.textSecondary} />} />
              <TButton label={ptBR.hymnal.hideLetter} variant="secondary" disabled accessibilityState={{ disabled: true }} icon={<Icon name="eyeOff" size={16} color={colors.textSecondary} />} />
              <TButton label={ptBR.hymnal.queue} variant="secondary" disabled accessibilityState={{ disabled: true }} icon={<Icon name="inputs" size={16} color={colors.textSecondary} />} />
              <TButton label={ptBR.hymnal.search} variant="secondary" disabled accessibilityState={{ disabled: true }} icon={<Icon name="qr" size={16} color={colors.textSecondary} />} />
            </View>
            <Text style={styles.apiComment}>{ptBR.hymnal.apiNote}</Text>
          </View>
        </>
      ) : (
        <EmptyState title={ptBR.hymnal.emptyTitle} body={ptBR.hymnal.emptyBody} icon="hymn" />
      )}
    </ScreenShell>
  );
}

const styles = StyleSheet.create({
  screenContent: { paddingTop: spacing.md, paddingBottom: spacing.xxl },
  headerText: { gap: 5 },
  hymnTitle: { color: colors.text, fontFamily: typography.semibold, fontSize: 20, lineHeight: 26 },
  hymnMeta: { color: colors.textSecondary, fontFamily: typography.body, fontSize: 12 },
  hymnCard: { minHeight: 220, backgroundColor: '#0E1626', borderColor: colors.live, borderWidth: 2, justifyContent: 'center', alignItems: 'center', padding: spacing.xl },
  hymnCardHeader: { width: '100%', flexDirection: 'row', justifyContent: 'space-between', alignItems: 'center', position: 'absolute', left: spacing.lg, right: spacing.lg, top: spacing.md },
  stanzaTag: { color: '#9DB2D6', fontFamily: typography.bold, fontSize: 10, letterSpacing: 1, textTransform: 'uppercase' },
  hymnNumber: { color: colors.white, fontFamily: typography.mono, fontSize: 11 },
  lyricText: { color: colors.white, fontFamily: typography.semibold, fontSize: 17, lineHeight: 26, textAlign: 'center' },
  actionsSection: { gap: spacing.sm },
  actionHelp: { color: colors.textSecondary, fontFamily: typography.body, fontSize: 12, lineHeight: 17 },
  disabledActions: { gap: 8 },
  apiComment: { color: colors.textTertiary, fontFamily: typography.mono, fontSize: 11 },
});
