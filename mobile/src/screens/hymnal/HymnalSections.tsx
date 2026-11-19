import { Pressable, Text, TextInput, View, StyleSheet } from 'react-native';
import type { HymnalState } from '../../api/protocol';
import { Card } from '../../components/Card';
import { Icon } from '../../components/Icon';
import { SectionLabel } from '../../components/ScreenShell';
import { TButton } from '../../components/TButton';
import { t } from '../../i18n';
import { colors, radius, spacing, typography } from '../../theme/tokens';

type HymnAction = (name: string, params?: Record<string, string | number | boolean>) => void;

export function StanzaPicker({ hymn, disabled, onCall }: { hymn: HymnalState; disabled: boolean; onCall: HymnAction }) {
  return (
    <View style={styles.section}>
      <SectionLabel>{t.hymnal.stanzasTitle}</SectionLabel>
      <View style={styles.stanzaList}>
        {Array.from({ length: Math.max(0, hymn.stanzas) }, (_, index) => {
          const stanza = index + 1;
          const selected = !hymn.chorus && stanza === hymn.stanza;
          return <Pressable
            key={stanza}
            accessibilityRole="button"
            accessibilityLabel={t.hymnal.stanzaTitle(stanza)}
            accessibilityState={{ disabled, selected }}
            disabled={disabled}
            onPress={() => onCall('HymnStanza', { value: stanza })}
            style={[styles.stanzaChip, selected && styles.stanzaSelected, disabled && styles.disabled]}
          ><Text style={[styles.stanzaChipText, selected && styles.stanzaChipTextSelected]}>{String(stanza).padStart(2, '0')}</Text></Pressable>;
        })}
        <Pressable
          accessibilityRole="button"
          accessibilityLabel={t.hymnal.chorus}
          accessibilityState={{ disabled, selected: hymn.chorus }}
          disabled={disabled}
          onPress={() => onCall('HymnStanza', { value: 'chorus' })}
          style={[styles.stanzaChip, hymn.chorus && styles.stanzaSelected, disabled && styles.disabled]}
        ><Text style={[styles.stanzaChipText, hymn.chorus && styles.stanzaChipTextSelected]}>{t.hymnal.chorusShort}</Text></Pressable>
      </View>
    </View>
  );
}

export function HymnQueueSection({ hymn, disabled, onCall }: { hymn: HymnalState; disabled: boolean; onCall: HymnAction }) {
  const queueDisabled = disabled || hymn.queue.length < 2;
  return (
    <View style={styles.section}>
      <View style={styles.sectionHeading}>
        <SectionLabel>{t.hymnal.queueTitle}</SectionLabel>
        <Text style={styles.count}>{t.hymnal.queuePosition(hymn.queue.length)}</Text>
      </View>
      {hymn.queue.length ? <View style={styles.queueList}>
        {hymn.queue.map((item, index) => <View key={`${item.hymnal ?? ''}:${item.number ?? index}:${index}`} style={[styles.queueRow, item.current && styles.queueCurrent]}>
          <Text style={styles.queueNumber}>{item.number === null ? '—' : String(item.number).padStart(3, '0')}</Text>
          <View style={styles.queueCopy}>
            <Text numberOfLines={1} style={styles.queueTitle}>{item.title || (item.number === null ? t.hymnal.queueUnknownHymn : t.hymnal.hymnNumber(item.number))}</Text>
            <Text numberOfLines={1} style={styles.queueMeta}>{item.hymnal ?? ''}</Text>
          </View>
          {item.current ? <Text style={styles.currentTag}>{t.hymnal.queueCurrent}</Text> : null}
        </View>)}
      </View> : <Card style={styles.emptyQueue}>
        <Icon name="inputs" size={18} color={colors.textTertiary} />
        <Text style={styles.emptyQueueText}>{t.hymnal.queueEmpty}</Text>
      </Card>}
      <View style={styles.controls}>
        <TButton label={t.hymnal.queuePreviousShort} variant="secondary" disabled={queueDisabled} accessibilityLabel={t.hymnal.queuePrevious} accessibilityState={{ disabled: queueDisabled }} onPress={() => onCall('HymnQueuePrevious')} style={styles.previousButton} />
        <TButton label={t.hymnal.queueNextShort} variant="secondary" disabled={queueDisabled} accessibilityLabel={t.hymnal.queueNext} accessibilityState={{ disabled: queueDisabled }} onPress={() => onCall('HymnQueueNext')} style={styles.nextButton} />
      </View>
    </View>
  );
}

export function HymnLookupSection({
  number, setNumber, disabled, onPresent, onAdd,
}: { number: string; setNumber: (value: string) => void; disabled: boolean; onPresent: () => void; onAdd: () => void }) {
  const actionDisabled = disabled || !number;
  return (
    <View style={styles.section}>
      <SectionLabel>{t.hymnal.searchTitle}</SectionLabel>
      <Text style={styles.searchHelp}>{t.hymnal.numberOnly}</Text>
      <TextInput
        accessibilityLabel={t.hymnal.searchAccessible}
        accessibilityState={{ disabled }}
        editable={!disabled}
        value={number}
        onChangeText={(value) => setNumber(value.replace(/\D/g, '').slice(0, 6))}
        maxLength={6}
        keyboardType="number-pad"
        placeholder={t.hymnal.searchPlaceholder}
        placeholderTextColor={colors.textTertiary}
        style={styles.searchField}
      />
      <View style={styles.controls}>
        <TButton label={t.hymnal.presentHymn} variant="primary" disabled={actionDisabled} accessibilityState={{ disabled: actionDisabled }} onPress={onPresent} style={styles.previousButton} />
        <TButton label={t.hymnal.addToQueue} variant="secondary" disabled={actionDisabled} accessibilityState={{ disabled: actionDisabled }} onPress={onAdd} style={styles.nextButton} />
      </View>
    </View>
  );
}

const styles = StyleSheet.create({
  section: { gap: spacing.sm },
  stanzaList: { flexDirection: 'row', flexWrap: 'wrap', gap: 8 },
  stanzaChip: { minWidth: 44, minHeight: 44, paddingHorizontal: 12, borderRadius: radius.md, borderWidth: 1, borderColor: colors.border, backgroundColor: colors.surface, alignItems: 'center', justifyContent: 'center' },
  stanzaSelected: { borderColor: colors.accent, backgroundColor: colors.selected },
  stanzaChipText: { color: colors.textSecondary, fontFamily: typography.mono, fontSize: 13 },
  stanzaChipTextSelected: { color: colors.white },
  disabled: { opacity: 0.55 },
  sectionHeading: { flexDirection: 'row', alignItems: 'center', justifyContent: 'space-between' },
  count: { color: colors.textSecondary, fontFamily: typography.mono, fontSize: 11 },
  queueList: { gap: 6 },
  queueRow: { minHeight: 56, paddingHorizontal: 10, paddingVertical: 8, borderRadius: radius.md, borderWidth: 1, borderColor: colors.border, backgroundColor: colors.surface, flexDirection: 'row', alignItems: 'center', gap: 10 },
  queueCurrent: { borderColor: colors.accent, backgroundColor: colors.selected },
  queueNumber: { width: 38, color: colors.textSecondary, fontFamily: typography.mono, fontSize: 12 },
  queueCopy: { flex: 1, minWidth: 0, gap: 2 },
  queueTitle: { color: colors.text, fontFamily: typography.semibold, fontSize: 13 },
  queueMeta: { color: colors.textSecondary, fontFamily: typography.body, fontSize: 11 },
  currentTag: { color: colors.white, backgroundColor: colors.liveLabel, paddingHorizontal: 8, paddingVertical: 4, borderRadius: 5, fontFamily: typography.bold, fontSize: 9, letterSpacing: 0.6 },
  emptyQueue: { minHeight: 60, flexDirection: 'row', alignItems: 'center', gap: 10 },
  emptyQueueText: { flex: 1, color: colors.textSecondary, fontFamily: typography.body, fontSize: 12, lineHeight: 17 },
  searchHelp: { color: colors.textSecondary, fontFamily: typography.body, fontSize: 12, lineHeight: 17 },
  searchField: { minHeight: 48, paddingHorizontal: 12, borderRadius: radius.md, borderWidth: 1, borderColor: colors.borderStrong, backgroundColor: colors.input, color: colors.text, fontFamily: typography.body, fontSize: 14 },
  controls: { flexDirection: 'row', gap: spacing.sm },
  previousButton: { flex: 1 },
  nextButton: { flex: 1 },
});
