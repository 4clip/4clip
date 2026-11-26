import { useMemo, useState } from 'react';
import * as Haptics from 'expo-haptics';
import { Pressable, ScrollView, StyleSheet, Text, View, useWindowDimensions } from 'react-native';
import type { FourclipInput } from '../api/protocol';
import { inputRef } from '../api/protocol';
import { useFourclipStore } from '../store/useFourclipStore';
import { t } from '../i18n';
import { colors, radius, spacing, typography } from '../theme/tokens';
import { PreviewFrame } from '../components/PreviewFrame';
import { InputCard } from '../components/InputCard';
import { EmptyState, InlineAlert, ScreenShell } from '../components/ScreenShell';
import { Icon } from '../components/Icon';
import { TButton } from '../components/TButton';
import { useSnapshotPolling, inputSnapshot } from './useSnapshotPolling';
import { autoFadeMs, effectiveFilter, gridItemWidth, matchesFilter, visibleFilters, type InputFilter } from './inputsView';

const GridColumns = 3;
const GridGap = spacing.sm;

export function InputsScreen() {
  const state = useFourclipStore((store) => store.state);
  const status = useFourclipStore((store) => store.status);
  const target = useFourclipStore((store) => store.target);
  const hasPermission = useFourclipStore((store) => store.hasPermission);
  const call = useFourclipStore((store) => store.call);
  const { width: windowWidth } = useWindowDimensions();
  const [chosenFilter, setFilter] = useState<InputFilter>('all');
  const canControl = status === 'connected' && hasPermission('inputs');
  const snapshots = useSnapshotPolling(status, target, state);

  const filter = effectiveFilter(chosenFilter, state.inputs);
  // Quando o filtro escolhido fica vazio, "Todos" passa a valer de vez, e não só até o input voltar
  // (ajuste de estado durante a renderização, o padrão do React para estado derivado).
  if (filter !== chosenFilter) setFilter(filter);
  const filters = useMemo(() => visibleFilters(state.inputs), [state.inputs]);
  const filteredInputs = useMemo(() => state.inputs.filter((input) => matchesFilter(input, filter)), [filter, state.inputs]);
  const activeOverlays = state.overlays.flatMap((input, index) => input ? [index + 1] : []);
  const cardWidth = gridItemWidth(windowWidth - spacing.lg * 2, GridColumns, GridGap);

  const fire = (name: string, params?: Record<string, string | number | boolean>, haptic = false) => {
    if (haptic) void Haptics.selectionAsync().catch(() => undefined);
    void call(name, params).catch(() => undefined);
  };
  const selectPreview = (input: FourclipInput) => fire('PreviewInput', { input: inputRef(input) });

  return (
    <ScreenShell
      title={t.inputs.title}
      contentContainerStyle={styles.screenContent}
      footerContent={<ControlDock canControl={canControl} fadeMs={autoFadeMs(state.transitions)} fire={fire} />}
    >
      {state.streaming ? (
        <View style={styles.livePill} accessibilityLabel={t.inputs.liveAccessibility}>
          <View style={styles.liveDot} />
          <Text style={styles.liveText}>{t.inputs.live}</Text>
        </View>
      ) : null}

      {status !== 'connected' ? <InlineAlert message={status === 'reconnecting' ? t.connection.reconnecting : t.common.connectionRequired} warning={status === 'reconnecting'} /> : null}
      {status === 'connected' && !hasPermission('inputs') ? <InlineAlert message={t.inputs.permissionsNeeded} warning /> : null}

      <View style={styles.monitorRow} accessibilityLabel={t.inputs.previewProgram}>
        <PreviewFrame input={state.preview} mode="preview" snapshotUri={snapshots.preview} />
        <PreviewFrame input={state.program} mode="program" snapshotUri={snapshots.program} overlays={activeOverlays} ftb={state.ftb} />
      </View>

      <ScrollView horizontal showsHorizontalScrollIndicator={false} style={styles.filterScroll} contentContainerStyle={styles.filters} accessibilityRole="tablist" accessibilityLabel={t.inputs.filtersLabel}>
        {filters.map(({ filter: value, count }) => {
          const active = filter === value;
          return (
            <Pressable
              key={value}
              accessibilityRole="tab"
              accessibilityState={{ selected: active }}
              accessibilityLabel={`${t.inputs.filters[value]}, ${count}`}
              onPress={() => setFilter(value)}
              hitSlop={4}
              style={[styles.filterChip, active && styles.filterChipActive]}
            >
              <Text style={[styles.filterText, active && styles.filterTextActive]}>{t.inputs.filters[value]}</Text>
              <Text style={[styles.filterCount, active && styles.filterTextActive]}>{count}</Text>
            </Pressable>
          );
        })}
      </ScrollView>

      {!state.inputs.length ? (
        <EmptyState title={t.inputs.noInputs} body={t.common.noData} icon="connection" />
      ) : (
        <View style={styles.inputGrid}>
          {filteredInputs.map((input) => (
            <InputCard
              key={input.id}
              input={input}
              width={cardWidth}
              snapshotUri={inputSnapshot(input, snapshots)}
              disabled={!canControl}
              onPreview={() => selectPreview(input)}
            />
          ))}
        </View>
      )}
    </ScreenShell>
  );
}

interface ControlDockProps {
  canControl: boolean;
  fadeMs: number;
  fire: (name: string, params?: Record<string, string | number | boolean>, haptic?: boolean) => void;
}

/** Barra fixa embaixo, na altura do polegar: overlays e FTB em cima, CUT e AUTO embaixo. */
function ControlDock({ canControl, fadeMs, fire }: ControlDockProps) {
  const state = useFourclipStore((store) => store.state);
  const fadeDuration = t.inputs.transitionDuration((fadeMs / 1000).toFixed(1));
  return (
    <View style={styles.dock}>
      <View style={styles.overlayRow} accessibilityLabel={t.inputs.overlays}>
        {state.overlays.map((overlay, index) => {
          const number = index + 1;
          const active = !!overlay;
          const disabled = !canControl || (!active && !state.preview);
          return (
            <TButton
              key={number}
              label={t.inputs.overlayShortLabel(number)}
              variant={active ? 'primary' : 'secondary'}
              compact
              disabled={disabled}
              accessibilityLabel={active ? t.inputs.turnOverlayOff(number) : t.inputs.setOverlay(number)}
              accessibilityState={{ selected: active, disabled }}
              onPress={() => fire(active ? `OverlayInput${number}Out` : `OverlayInput${number}In`, active || !state.preview ? undefined : { input: inputRef(state.preview) })}
              style={styles.overlayButton}
            />
          );
        })}
        <TButton
          label={t.inputs.ftbShort}
          variant={state.ftb ? 'danger' : 'secondary'}
          compact
          icon={<Icon name="fade" size={14} color={state.ftb ? colors.danger : colors.textButton} />}
          accessibilityLabel={state.ftb ? t.inputs.deactivateFtb : t.inputs.activateFtb}
          accessibilityState={{ selected: state.ftb, disabled: !canControl }}
          disabled={!canControl}
          onPress={() => fire('FadeToBlack', undefined, true)}
          style={styles.ftbButton}
        />
      </View>
      <View style={styles.transitionRow}>
        <TButton label={t.inputs.cut} variant="secondary" style={styles.cutButton} disabled={!canControl} onPress={() => fire('Cut', undefined, true)} />
        <TButton
          label={t.inputs.auto}
          detail={t.inputs.autoDetail(fadeDuration)}
          variant="primary"
          style={styles.autoButton}
          disabled={!canControl}
          accessibilityLabel={t.inputs.autoAccessibility(fadeDuration)}
          accessibilityHint={t.inputs.autoHint}
          onPress={() => fire('Fade', { duration: fadeMs }, true)}
          onLongPress={() => fire('QuickPlay', undefined, true)}
        />
      </View>
    </View>
  );
}

const styles = StyleSheet.create({
  screenContent: { paddingTop: spacing.md, paddingBottom: spacing.xl, gap: spacing.md },
  livePill: { minHeight: 32, alignSelf: 'flex-end', paddingHorizontal: 10, borderRadius: radius.pill, borderWidth: 1, borderColor: colors.liveBorder, backgroundColor: colors.liveBackground, flexDirection: 'row', alignItems: 'center', gap: 7 },
  liveDot: { width: 8, height: 8, borderRadius: 4, backgroundColor: colors.live },
  liveText: { color: colors.white, fontFamily: typography.bold, fontSize: 10, letterSpacing: 0.7 },
  monitorRow: { flexDirection: 'row', gap: 10 },
  filterScroll: { flexGrow: 0 },
  filters: { gap: 6, alignItems: 'center' },
  filterChip: { minHeight: 36, paddingHorizontal: 12, flexDirection: 'row', alignItems: 'center', gap: 7, justifyContent: 'center', borderRadius: radius.pill, borderWidth: 1, borderColor: colors.borderStrong, backgroundColor: colors.chip },
  filterChipActive: { borderColor: colors.accent, backgroundColor: colors.selected },
  filterText: { color: colors.textSecondary, fontFamily: typography.medium, fontSize: 12 },
  filterCount: { color: colors.textTertiary, fontFamily: typography.mono, fontSize: 10 },
  filterTextActive: { color: colors.accentStrong },
  inputGrid: { flexDirection: 'row', flexWrap: 'wrap', gap: GridGap },
  dock: { gap: spacing.sm },
  overlayRow: { flexDirection: 'row', gap: 5 },
  overlayButton: { flex: 1, minWidth: 0, paddingHorizontal: 4 },
  ftbButton: { flex: 1, minWidth: 0, paddingHorizontal: 4, gap: 4 },
  transitionRow: { flexDirection: 'row', gap: spacing.sm },
  cutButton: { flex: 1, minHeight: 56 },
  autoButton: { flex: 1.4, minHeight: 56 },
});
