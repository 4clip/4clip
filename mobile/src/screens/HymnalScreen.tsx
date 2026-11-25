import { StyleSheet, Text, View } from 'react-native';
import type { HymnalState, HymnChanged } from '../api/protocol';
import { useFourclipStore } from '../store/useFourclipStore';
import { t } from '../i18n';
import { colors, spacing, typography } from '../theme/tokens';
import { Card } from '../components/Card';
import { EmptyState, InlineAlert, ScreenShell, SectionLabel } from '../components/ScreenShell';
import { Icon } from '../components/Icon';
import { TButton } from '../components/TButton';
import { HymnQueueSection } from './hymnal/HymnQueueSection';
import { HymnSearchSection } from './hymnal/HymnSearchSection';
import { StanzaPicker } from './hymnal/HymnalSections';

export function HymnalScreen() {
  const hymnState = useFourclipStore((store) => store.state.hymnal);
  const hymnEvent = useFourclipStore((store) => store.state.hymn);
  const status = useFourclipStore((store) => store.status);
  const hasPermission = useFourclipStore((store) => store.permissions.includes('inputs'));
  const canRead = useFourclipStore((store) => store.permissions.includes('read'));
  const call = useFourclipStore((store) => store.call);
  const searchHymns = useFourclipStore((store) => store.searchHymns);
  const hymn = hymnState ?? fromHymnEvent(hymnEvent);
  const presentation = hymn?.presentation === 'main' ? t.hymnal.mainPresentation : hymn?.presentation ?? '';
  const hymnMeta = hymn ? [hymn.hymnal, presentation ? t.hymnal.presentation(presentation) : null, t.hymnal.progress(hymn.stanza, hymn.stanzas)].filter(Boolean).join(' · ') : '';
  const run = (name: string, params?: Record<string, string | number | boolean>) => void call(name, params);
  const controlsDisabled = status !== 'connected' || !hasPermission;

  return (
    <ScreenShell
      title={t.hymnal.title}
      contentContainerStyle={styles.screenContent}
      footerContent={hymn && hymn.number !== null ? (
        <View style={styles.footerControls}>
          <TButton
            label={hymn.hidden ? t.hymnal.showLetter : t.hymnal.hideLetter}
            variant="secondary"
            disabled={controlsDisabled}
            accessibilityLabel={hymn.hidden ? t.hymnal.showLetter : t.hymnal.hideLetter}
            accessibilityState={{ disabled: controlsDisabled }}
            icon={<Icon name={hymn.hidden ? 'eye' : 'eyeOff'} size={16} color={colors.textSecondary} />}
            onPress={() => run(hymn.hidden ? 'HymnShow' : 'HymnHide')}
          />
          <View style={styles.controls}>
            <TButton label={t.hymnal.previous} variant="secondary" disabled={controlsDisabled} accessibilityState={{ disabled: controlsDisabled }} icon={<Icon name="back" size={18} color={colors.textSecondary} />} style={styles.previousButton} onPress={() => run('HymnPrevious')} />
            <TButton label={t.hymnal.next} variant="primary" disabled={controlsDisabled} accessibilityState={{ disabled: controlsDisabled }} icon={<Icon name="forward" size={18} color={colors.white} />} style={styles.nextButton} onPress={() => run('HymnNext')} />
          </View>
        </View>
      ) : undefined}
    >
      {status !== 'connected' ? <InlineAlert message={status === 'reconnecting' ? t.connection.reconnecting : t.common.connectionRequired} warning={status === 'reconnecting'} /> : null}
      {!hasPermission && status === 'connected' ? <InlineAlert message={t.common.noPermission} /> : null}
      {hymn ? <>
        {hymn.number !== null ? <>
          <View style={styles.headerText}>
            <SectionLabel>{t.hymnal.current}</SectionLabel>
            <Text style={styles.hymnTitle}>{t.hymnal.hymnTitle(hymn.number, hymn.title ?? '')}</Text>
            <Text style={styles.hymnMeta}>{hymnMeta}</Text>
          </View>

          <View style={styles.programSection} accessibilityLabel={t.hymnal.program}>
            <Card style={styles.lyricFrame}>
              <Text style={styles.lyricTitle}>{hymn.chorus ? t.hymnal.chorus : hymn.end ? t.hymnal.endScreen : t.hymnal.stanza(hymn.stanza, hymn.stanzas)}</Text>
              <Text accessibilityLabel={t.hymnal.letter} style={styles.lyricText}>
                {hymn.hidden ? t.hymnal.hiddenLetter : hymn.end ? t.hymnal.endScreen : hymn.lines || hymn.text}
              </Text>
              <View style={styles.programBadge}><Text style={styles.programText}>{t.hymnal.program}</Text></View>
            </Card>
          </View>

          <StanzaPicker hymn={hymn} disabled={controlsDisabled} onCall={run} />
        </> : <EmptyState title={t.hymnal.noCurrentTitle} body={t.hymnal.noCurrentBody} icon="hymn" />}
      </> : <EmptyState title={t.hymnal.emptyTitle} body={t.hymnal.emptyBody} icon="hymn" />}
      {hymn ? <HymnQueueSection hymn={hymn} disabled={controlsDisabled} onCall={run} /> : null}
      <HymnSearchSection
        searchDisabled={status !== 'connected' || !canRead}
        actionsDisabled={controlsDisabled}
        searchHymns={searchHymns}
        onOpen={(result) => run('HymnOpen', { number: result.number, hymnal: result.hymnal })}
        onAdd={(result) => run('HymnQueueAdd', { number: result.number, hymnal: result.hymnal })}
      />
    </ScreenShell>
  );
}

function fromHymnEvent(event: HymnChanged | null): HymnalState | null {
  if (!event || event.presentation !== 'main') return null;
  return {
    presentation: event.presentation,
    input: null,
    hymnal: event.hymnal,
    number: event.number,
    title: event.title,
    stanza: event.stanza,
    stanzas: event.stanzas,
    chorus: event.chorus,
    end: false,
    text: event.text,
    lines: event.lines,
    hidden: false,
    queue: [],
  };
}

const styles = StyleSheet.create({
  screenContent: { paddingTop: spacing.md, paddingBottom: spacing.xxl, gap: spacing.md },
  headerText: { gap: 5 },
  hymnTitle: { color: colors.text, fontFamily: typography.semibold, fontSize: 18, lineHeight: 24 },
  hymnMeta: { color: colors.textSecondary, fontFamily: typography.body, fontSize: 12 },
  programSection: { gap: spacing.sm },
  lyricFrame: { minHeight: 170, backgroundColor: colors.lyricBackground, borderColor: colors.live, borderWidth: 2, justifyContent: 'center', alignItems: 'center', padding: spacing.lg, gap: spacing.sm },
  lyricTitle: { color: colors.lyricLabel, fontFamily: typography.bold, fontSize: 10, letterSpacing: 1, textTransform: 'uppercase', textAlign: 'center' },
  lyricText: { color: colors.white, fontFamily: typography.semibold, fontSize: 16, lineHeight: 23, textAlign: 'center' },
  programBadge: { position: 'absolute', top: 8, right: 8, minHeight: 22, paddingHorizontal: 8, borderRadius: 5, backgroundColor: colors.liveLabel, justifyContent: 'center' },
  programText: { color: colors.white, fontFamily: typography.bold, fontSize: 10, letterSpacing: 0.8 },
  footerControls: { gap: spacing.sm },
  controls: { flexDirection: 'row', gap: spacing.sm },
  previousButton: { flex: 1 },
  nextButton: { flex: 1 },
});
