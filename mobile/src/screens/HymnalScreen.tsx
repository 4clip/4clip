import { Pressable, StyleSheet, Text, TextInput, View } from 'react-native';
import { useTakeStore } from '../store/useTakeStore';
import { ptBR } from '../i18n/pt-BR';
import { colors, radius, spacing, typography } from '../theme/tokens';
import { Card } from '../components/Card';
import { EmptyState, InlineAlert, ScreenShell, SectionLabel } from '../components/ScreenShell';
import { Icon } from '../components/Icon';
import { TButton } from '../components/TButton';

export function HymnalScreen() {
  const hymn = useTakeStore((store) => store.state.hymn);
  const status = useTakeStore((store) => store.status);
  const presentation = hymn?.presentation === 'main' ? ptBR.hymnal.mainPresentation : hymn?.presentation ?? '';
  const stanzaCount = Math.max(1, hymn?.stanzas ?? 1);
  const hymnMeta = hymn ? [hymn.hymnal, presentation ? ptBR.hymnal.presentation(presentation) : null, ptBR.hymnal.progress(hymn.stanza, hymn.stanzas)].filter(Boolean).join(' · ') : '';

  return (
    <ScreenShell
      title={ptBR.hymnal.title}
      contentContainerStyle={styles.screenContent}
      footerContent={hymn ? (
        <View style={styles.footerControls}>
          {/* Aguarda API do Meu Hinário: ocultar a letra não tem função disponível. */}
          <TButton label={ptBR.hymnal.hideLetter} variant="secondary" disabled accessibilityLabel={ptBR.hymnal.hideLetter} icon={<Icon name="eyeOff" size={16} color={colors.textSecondary} />} style={styles.hideButton} />
          <View style={styles.controls}>
            {/* Aguarda API do Meu Hinário: não há funções de navegação de estrofes. */}
            <TButton label={ptBR.hymnal.previous} variant="secondary" disabled accessibilityLabel={ptBR.hymnal.previous} icon={<Icon name="back" size={18} color={colors.textSecondary} />} style={styles.previousButton} />
            <TButton label={ptBR.hymnal.next} variant="primary" disabled accessibilityLabel={ptBR.hymnal.next} icon={<Icon name="forward" size={18} color={colors.white} />} style={styles.nextButton} />
          </View>
        </View>
      ) : undefined}
    >
      {status !== 'connected' ? <InlineAlert message={status === 'reconnecting' ? ptBR.connection.reconnecting : ptBR.common.connectionRequired} warning={status === 'reconnecting'} /> : null}
      <Text style={styles.nextVersion}>{ptBR.hymnal.nextVersion}</Text>
      {hymn ? (
        <>
          <View style={styles.headerText}>
            <SectionLabel>{ptBR.hymnal.current}</SectionLabel>
            <Text style={styles.hymnTitle}>{ptBR.hymnal.hymnTitle(hymn.number, hymn.title)}</Text>
            <Text style={styles.hymnMeta}>{hymnMeta}</Text>
          </View>

          <View style={styles.programSection} accessibilityLabel={ptBR.hymnal.program}>
            <Card style={styles.lyricFrame}>
              <Text style={styles.lyricTitle}>{ptBR.hymnal.hymnNumber(hymn.number)} · {hymn.chorus ? ptBR.hymnal.chorus : ptBR.hymnal.stanza(hymn.stanza, hymn.stanzas)}</Text>
              <Text accessibilityLabel={ptBR.hymnal.letter} style={styles.lyricText}>{hymn.text}</Text>
              <View style={styles.programBadge}><Text style={styles.programText}>{ptBR.hymnal.program}</Text></View>
            </Card>
          </View>

          <View style={styles.section}>
            <SectionLabel>{ptBR.hymnal.stanzasTitle}</SectionLabel>
            <View style={styles.stanzaList}>
              {Array.from({ length: stanzaCount }, (_, index) => {
                const number = index + 1;
                const selected = !hymn.chorus && number === hymn.stanza;
                return (
                  // Aguarda API do Meu Hinário: a tela recebe apenas a estrofe atual.
                  <Pressable
                    key={number}
                    accessibilityRole="button"
                    accessibilityLabel={ptBR.hymnal.stanzaTitle(number)}
                    accessibilityState={{ disabled: true, selected }}
                    disabled
                    style={[styles.stanzaRow, selected && styles.stanzaSelected]}
                  >
                    <View style={[styles.stanzaNumber, selected && styles.stanzaNumberSelected]}>
                      <Text style={[styles.stanzaNumberText, selected && styles.stanzaNumberTextSelected]}>{String(number).padStart(2, '0')}</Text>
                    </View>
                    <View style={styles.stanzaCopy}>
                      <Text style={[styles.stanzaName, selected && styles.stanzaNameSelected]}>{ptBR.hymnal.stanzaTitle(number)}</Text>
                      <Text numberOfLines={1} style={styles.stanzaPreview}>{selected ? hymn.text : ptBR.hymnal.stanzaTextUnavailable}</Text>
                    </View>
                    {selected ? <Text style={styles.currentTag}>{ptBR.hymnal.current}</Text> : null}
                  </Pressable>
                );
              })}
              {hymn.chorus ? (
                // Aguarda API do Meu Hinário: o plugin só informa o refrão atual.
                <Pressable accessibilityRole="button" accessibilityLabel={ptBR.hymnal.chorus} accessibilityState={{ disabled: true, selected: true }} disabled style={[styles.stanzaRow, styles.stanzaSelected]}>
                  <View style={[styles.stanzaNumber, styles.stanzaNumberSelected]}><Text style={[styles.stanzaNumberText, styles.stanzaNumberTextSelected]}>R</Text></View>
                  <View style={styles.stanzaCopy}><Text style={[styles.stanzaName, styles.stanzaNameSelected]}>{ptBR.hymnal.chorus}</Text><Text numberOfLines={1} style={styles.stanzaPreview}>{hymn.text}</Text></View>
                  <Text style={styles.currentTag}>{ptBR.hymnal.current}</Text>
                </Pressable>
              ) : null}
            </View>
          </View>

          <View style={styles.section}>
            <View style={styles.sectionHeading}>
              <SectionLabel>{ptBR.hymnal.queueTitle}</SectionLabel>
              <Text style={styles.count}>{ptBR.hymnal.queueCount}</Text>
            </View>
            {/* Aguarda API do Meu Hinário: o Take ainda não oferece fila de hinos. */}
            <Card style={styles.emptyQueue}>
              <Icon name="inputs" size={18} color={colors.textTertiary} />
              <Text style={styles.emptyQueueText}>{ptBR.hymnal.queueEmpty}</Text>
            </Card>
          </View>

          <View style={styles.section}>
            <SectionLabel>{ptBR.hymnal.searchTitle}</SectionLabel>
            {/* Aguarda API do Meu Hinário: busca não está disponível pelo Take. */}
            <TextInput
              accessibilityLabel={ptBR.hymnal.searchAccessible}
              accessibilityState={{ disabled: true }}
              editable={false}
              placeholder={ptBR.hymnal.searchPlaceholder}
              placeholderTextColor={colors.textTertiary}
              style={styles.searchField}
            />
          </View>

        </>
      ) : (
        <EmptyState title={ptBR.hymnal.emptyTitle} body={ptBR.hymnal.emptyBody} icon="hymn" />
      )}
    </ScreenShell>
  );
}

const styles = StyleSheet.create({
  screenContent: { paddingTop: spacing.md, paddingBottom: spacing.xxl, gap: spacing.md },
  nextVersion: { color: colors.textSecondary, fontFamily: typography.body, fontSize: 12, lineHeight: 17 },
  headerText: { gap: 5 },
  hymnTitle: { color: colors.text, fontFamily: typography.semibold, fontSize: 18, lineHeight: 24 },
  hymnMeta: { color: colors.textSecondary, fontFamily: typography.body, fontSize: 12 },
  programSection: { gap: spacing.sm },
  lyricFrame: { aspectRatio: 16 / 7, minHeight: 150, backgroundColor: colors.lyricBackground, borderColor: colors.live, borderWidth: 2, justifyContent: 'center', alignItems: 'center', padding: spacing.lg, gap: spacing.sm },
  lyricTitle: { color: colors.lyricLabel, fontFamily: typography.bold, fontSize: 10, letterSpacing: 1, textTransform: 'uppercase', textAlign: 'center' },
  lyricText: { color: colors.white, fontFamily: typography.semibold, fontSize: 16, lineHeight: 23, textAlign: 'center' },
  programBadge: { position: 'absolute', top: 8, right: 8, minHeight: 22, paddingHorizontal: 8, borderRadius: 5, backgroundColor: colors.liveLabel, justifyContent: 'center' },
  programText: { color: colors.white, fontFamily: typography.bold, fontSize: 10, letterSpacing: 0.8 },
  section: { gap: spacing.sm },
  stanzaList: { gap: 7 },
  stanzaRow: { minHeight: 56, paddingHorizontal: 10, paddingVertical: 8, borderRadius: radius.md, borderWidth: 1, borderColor: colors.border, backgroundColor: colors.surface, flexDirection: 'row', alignItems: 'center', gap: 10, opacity: 0.72 },
  stanzaSelected: { borderColor: colors.accent, backgroundColor: colors.selected, opacity: 1 },
  stanzaNumber: { width: 32, height: 32, borderRadius: 8, backgroundColor: colors.chip, alignItems: 'center', justifyContent: 'center' },
  stanzaNumberSelected: { backgroundColor: colors.primary },
  stanzaNumberText: { color: colors.textSecondary, fontFamily: typography.mono, fontSize: 12 },
  stanzaNumberTextSelected: { color: colors.white },
  stanzaCopy: { flex: 1, minWidth: 0, gap: 2 },
  stanzaName: { color: colors.textSecondary, fontFamily: typography.semibold, fontSize: 13 },
  stanzaNameSelected: { color: colors.text },
  stanzaPreview: { color: colors.textSecondary, fontFamily: typography.body, fontSize: 11 },
  currentTag: { color: colors.white, backgroundColor: colors.liveLabel, paddingHorizontal: 8, paddingVertical: 4, borderRadius: 5, fontFamily: typography.bold, fontSize: 9, letterSpacing: 0.6 },
  sectionHeading: { flexDirection: 'row', alignItems: 'center', justifyContent: 'space-between' },
  count: { color: colors.textSecondary, fontFamily: typography.mono, fontSize: 11 },
  emptyQueue: { minHeight: 60, flexDirection: 'row', alignItems: 'center', gap: 10 },
  emptyQueueText: { flex: 1, color: colors.textSecondary, fontFamily: typography.body, fontSize: 12, lineHeight: 17 },
  searchField: { minHeight: 48, paddingHorizontal: 12, borderRadius: radius.md, borderWidth: 1, borderColor: colors.borderStrong, backgroundColor: colors.input, color: colors.textTertiary, fontFamily: typography.body, fontSize: 14, opacity: 0.65 },
  footerControls: { gap: spacing.sm },
  controls: { flexDirection: 'row', gap: spacing.sm },
  hideButton: { flex: 1 },
  previousButton: { flex: 1, minHeight: 64 },
  nextButton: { flex: 1.5, minHeight: 64 },
});
