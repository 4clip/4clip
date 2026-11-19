import { Pressable, Text, View, StyleSheet } from 'react-native';
import type { HymnalState } from '../../api/protocol';
import { SectionLabel } from '../../components/ScreenShell';
import { t } from '../../i18n';
import { colors, radius, spacing, typography } from '../../theme/tokens';

export type HymnAction = (name: string, params?: Record<string, string | number | boolean>) => void;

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

const styles = StyleSheet.create({
  section: { gap: spacing.sm },
  stanzaList: { flexDirection: 'row', flexWrap: 'wrap', gap: 8 },
  stanzaChip: { minWidth: 44, minHeight: 44, paddingHorizontal: 12, borderRadius: radius.md, borderWidth: 1, borderColor: colors.border, backgroundColor: colors.surface, alignItems: 'center', justifyContent: 'center' },
  stanzaSelected: { borderColor: colors.accent, backgroundColor: colors.selected },
  stanzaChipText: { color: colors.textSecondary, fontFamily: typography.mono, fontSize: 13 },
  stanzaChipTextSelected: { color: colors.white },
  disabled: { opacity: 0.55 },
});
