import { useEffect, useRef, useState } from 'react';
import { StyleSheet, Text, TextInput, View } from 'react-native';
import type { HymnSearchResult } from '../../api/protocol';
import { Card } from '../../components/Card';
import { SectionLabel } from '../../components/ScreenShell';
import { TButton } from '../../components/TButton';
import { t } from '../../i18n';
import { FourclipSearchError } from '../../store/useFourclipStore';
import { colors, radius, spacing, typography } from '../../theme/tokens';

type SearchHymns = (query: string, options?: { hymnal?: string; limit?: number }) => Promise<HymnSearchResult[]>;

export function HymnSearchSection({
  searchDisabled, actionsDisabled, searchHymns, onOpen, onAdd,
}: { searchDisabled: boolean; actionsDisabled: boolean; searchHymns: SearchHymns; onOpen: (hymn: HymnSearchResult) => void; onAdd: (hymn: HymnSearchResult) => void }) {
  const [query, setQuery] = useState('');
  const [results, setResults] = useState<HymnSearchResult[]>([]);
  const [searching, setSearching] = useState(false);
  const [searched, setSearched] = useState(false);
  const [failed, setFailed] = useState(false);
  const searchRevision = useRef(0);

  useEffect(() => {
    const revision = ++searchRevision.current;
    const value = query.trim();
    if (!value || searchDisabled) return undefined;

    const timer = setTimeout(() => {
      setResults([]);
      setSearched(false);
      setFailed(false);
      setSearching(true);
      void searchHymns(value, { limit: 20 }).then((nextResults) => {
        if (revision !== searchRevision.current) return;
        setResults(nextResults);
        setSearched(true);
      }).catch((error: unknown) => {
        if (revision !== searchRevision.current) return;
        setFailed(!(error instanceof FourclipSearchError && error.code === 'not_available'));
      }).finally(() => {
        if (revision === searchRevision.current) setSearching(false);
      });
    }, 300);

    return () => {
      clearTimeout(timer);
      if (revision === searchRevision.current) searchRevision.current += 1;
    };
  }, [query, searchDisabled, searchHymns]);

  return (
    <View style={styles.section}>
      <SectionLabel>{t.hymnal.searchTitle}</SectionLabel>
      <Text style={styles.help}>{t.hymnal.searchHelp}</Text>
      <TextInput
        accessibilityLabel={t.hymnal.searchAccessible}
        accessibilityState={{ disabled: searchDisabled }}
        editable={!searchDisabled}
        value={query}
        onChangeText={(value) => {
          searchRevision.current += 1;
          setQuery(value);
          setResults([]);
          setSearching(false);
          setSearched(false);
          setFailed(false);
        }}
        placeholder={t.hymnal.searchPlaceholder}
        placeholderTextColor={colors.textTertiary}
        autoCapitalize="none"
        returnKeyType="search"
        style={styles.searchField}
      />
      {!searchDisabled && searching ? <Text accessibilityRole="text" style={styles.status}>{t.hymnal.searching}</Text> : null}
      {!searchDisabled && failed ? <Text accessibilityRole="alert" style={styles.status}>{t.hymnal.searchFailed}</Text> : null}
      {!searchDisabled && searched && !results.length ? <Text style={styles.status}>{t.hymnal.searchNoResults(query.trim())}</Text> : null}
      {!searchDisabled ? results.map((hymn) => (
        <Card key={`${hymn.hymnal}:${hymn.number}`} style={styles.resultCard}>
          <View style={styles.resultCopy}>
            <Text style={styles.resultTitle}>{t.hymnal.hymnTitle(hymn.number, hymn.title)}</Text>
            <Text style={styles.resultMeta}>{hymn.hymnal}</Text>
          </View>
          <View style={styles.resultActions}>
            <TButton compact label={t.hymnal.searchOpen} variant="primary" disabled={actionsDisabled} accessibilityState={{ disabled: actionsDisabled }} onPress={() => onOpen(hymn)} style={styles.actionButton} />
            <TButton compact label={t.hymnal.searchAddToQueue} disabled={actionsDisabled} accessibilityState={{ disabled: actionsDisabled }} onPress={() => onAdd(hymn)} style={styles.actionButton} />
          </View>
        </Card>
      )) : null}
    </View>
  );
}

const styles = StyleSheet.create({
  section: { gap: spacing.sm },
  help: { color: colors.textSecondary, fontFamily: typography.body, fontSize: 12, lineHeight: 17 },
  searchField: { minHeight: 48, paddingHorizontal: 12, borderRadius: radius.md, borderWidth: 1, borderColor: colors.borderStrong, backgroundColor: colors.input, color: colors.text, fontFamily: typography.body, fontSize: 14 },
  status: { color: colors.textSecondary, fontFamily: typography.body, fontSize: 12, lineHeight: 17 },
  resultCard: { gap: spacing.sm },
  resultCopy: { gap: 3 },
  resultTitle: { color: colors.text, fontFamily: typography.semibold, fontSize: 14 },
  resultMeta: { color: colors.textSecondary, fontFamily: typography.body, fontSize: 12 },
  resultActions: { flexDirection: 'row', gap: spacing.sm },
  actionButton: { flex: 1 },
});
