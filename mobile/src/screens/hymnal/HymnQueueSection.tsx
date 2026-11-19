import { Alert, StyleSheet, Text, View } from 'react-native';
import type { HymnalState } from '../../api/protocol';
import { Card } from '../../components/Card';
import { Icon } from '../../components/Icon';
import { SectionLabel } from '../../components/ScreenShell';
import { TButton } from '../../components/TButton';
import { t } from '../../i18n';
import { colors, radius, spacing, typography } from '../../theme/tokens';
import type { HymnAction } from './HymnalSections';

export function HymnQueueSection({ hymn, disabled, onCall }: { hymn: HymnalState; disabled: boolean; onCall: HymnAction }) {
  const currentIndex = hymn.queue.findIndex((item) => item.current);
  const previousDisabled = disabled || currentIndex <= 0;
  const nextDisabled = disabled || currentIndex < 0 || currentIndex >= hymn.queue.length - 1;

  return (
    <View style={styles.section}>
      <View style={styles.sectionHeading}>
        <SectionLabel>{t.hymnal.queueTitle}</SectionLabel>
        <Text style={styles.count}>{t.hymnal.queuePosition(hymn.queue.length)}</Text>
      </View>
      {hymn.queue.length ? <View style={styles.queueList}>
        {hymn.queue.map((item, index) => {
          const title = item.title || (item.number === null ? t.hymnal.queueUnknownHymn : t.hymnal.hymnNumber(item.number));
          return <View key={`${item.hymnal ?? ''}:${item.number ?? index}:${index}`} style={[styles.queueRow, item.current && styles.queueCurrent]}>
            <Text style={styles.queueNumber}>{item.number === null ? '—' : String(item.number).padStart(3, '0')}</Text>
            <View style={styles.queueCopy}>
              <Text numberOfLines={1} style={styles.queueTitle}>{title}</Text>
              <Text numberOfLines={1} style={styles.queueMeta}>{item.hymnal ?? ''}</Text>
            </View>
            {item.current ? <Text style={styles.currentTag}>{t.hymnal.queueCurrent}</Text> : (
              <View style={styles.itemActions}>
                <TButton compact label={t.hymnal.queueMoveUp} disabled={disabled || index === 0} accessibilityLabel={t.hymnal.queueMoveUpLabel(title)} accessibilityState={{ disabled: disabled || index === 0 }} onPress={() => onCall('HymnQueueMove', { from: index, to: index - 1 })} style={styles.itemButton} />
                <TButton compact label={t.hymnal.queueMoveDown} disabled={disabled || index === hymn.queue.length - 1} accessibilityLabel={t.hymnal.queueMoveDownLabel(title)} accessibilityState={{ disabled: disabled || index === hymn.queue.length - 1 }} onPress={() => onCall('HymnQueueMove', { from: index, to: index + 1 })} style={styles.itemButton} />
                <TButton compact label={t.hymnal.queueRemove} variant="danger" disabled={disabled} accessibilityLabel={t.hymnal.queueRemoveLabel(title)} accessibilityState={{ disabled }} onPress={() => confirmRemoval(title, index, onCall)} style={styles.itemButton} />
              </View>
            )}
          </View>;
        })}
      </View> : <Card style={styles.emptyQueue}>
        <Icon name="inputs" size={18} color={colors.textTertiary} />
        <Text style={styles.emptyQueueText}>{t.hymnal.queueEmpty}</Text>
      </Card>}
      <View style={styles.controls}>
        <TButton label={t.hymnal.queuePreviousShort} variant="secondary" disabled={previousDisabled} accessibilityLabel={t.hymnal.queuePrevious} accessibilityState={{ disabled: previousDisabled }} onPress={() => onCall('HymnQueuePrevious')} style={styles.controlButton} />
        <TButton label={t.hymnal.queueNextShort} variant="secondary" disabled={nextDisabled} accessibilityLabel={t.hymnal.queueNext} accessibilityState={{ disabled: nextDisabled }} onPress={() => onCall('HymnQueueNext')} style={styles.controlButton} />
      </View>
    </View>
  );
}

function confirmRemoval(title: string, index: number, onCall: HymnAction): void {
  Alert.alert(t.hymnal.queueRemoveTitle, t.hymnal.queueRemoveConfirmation(title), [
    { text: t.hymnal.queueRemoveCancel, style: 'cancel' },
    { text: t.hymnal.queueRemoveConfirm, style: 'destructive', onPress: () => onCall('HymnQueueRemove', { index }) },
  ]);
}

const styles = StyleSheet.create({
  section: { gap: spacing.sm },
  sectionHeading: { flexDirection: 'row', alignItems: 'center', justifyContent: 'space-between' },
  count: { color: colors.textSecondary, fontFamily: typography.mono, fontSize: 11 },
  queueList: { gap: 8 },
  queueRow: { gap: 8, padding: 10, borderRadius: radius.md, borderWidth: 1, borderColor: colors.border, backgroundColor: colors.surface },
  queueCurrent: { borderColor: colors.accent, backgroundColor: colors.selected },
  queueNumber: { color: colors.textSecondary, fontFamily: typography.mono, fontSize: 12 },
  queueCopy: { minWidth: 0, gap: 2 },
  queueTitle: { color: colors.text, fontFamily: typography.semibold, fontSize: 13 },
  queueMeta: { color: colors.textSecondary, fontFamily: typography.body, fontSize: 11 },
  currentTag: { alignSelf: 'flex-start', color: colors.white, backgroundColor: colors.liveLabel, paddingHorizontal: 8, paddingVertical: 4, borderRadius: 5, fontFamily: typography.bold, fontSize: 9, letterSpacing: 0.6 },
  itemActions: { flexDirection: 'row', gap: 6 },
  itemButton: { flex: 1, paddingHorizontal: 4 },
  emptyQueue: { minHeight: 60, flexDirection: 'row', alignItems: 'center', gap: 10 },
  emptyQueueText: { flex: 1, color: colors.textSecondary, fontFamily: typography.body, fontSize: 12, lineHeight: 17 },
  controls: { flexDirection: 'row', gap: spacing.sm },
  controlButton: { flex: 1 },
});
