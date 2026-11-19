import { useMemo, useState } from 'react';
import * as Haptics from 'expo-haptics';
import { Pressable, StyleSheet, Text, View } from 'react-native';
import type { InputKind, TakeInput } from '../api/protocol';
import { inputRef } from '../api/protocol';
import { useTakeStore } from '../store/useTakeStore';
import { ptBR } from '../i18n/pt-BR';
import { colors, radius, spacing, typography } from '../theme/tokens';
import { PreviewFrame } from '../components/PreviewFrame';
import { InputCard } from '../components/InputCard';
import { EmptyState, InlineAlert, ScreenShell, SectionLabel } from '../components/ScreenShell';
import { Icon } from '../components/Icon';
import { TButton } from '../components/TButton';
import { useSnapshotPolling, inputSnapshot } from './useSnapshotPolling';

type Filter = 'all' | 'camera' | 'screen' | 'media' | 'other';

function groupOf(kind: InputKind): Exclude<Filter, 'all'> {
  if (kind === 'camera') return 'camera';
  if (kind === 'screen') return 'screen';
  if (kind === 'video' || kind === 'image' || kind === 'list') return 'media';
  return 'other';
}

export function InputsScreen() {
  const state = useTakeStore((store) => store.state);
  const status = useTakeStore((store) => store.status);
  const target = useTakeStore((store) => store.target);
  const hasPermission = useTakeStore((store) => store.hasPermission);
  const call = useTakeStore((store) => store.call);
  const [filter, setFilter] = useState<Filter>('all');
  const canControl = status === 'connected' && hasPermission('inputs');
  const snapshots = useSnapshotPolling(status, target, state);

  const filteredInputs = useMemo(() => filter === 'all' ? state.inputs : state.inputs.filter((input) => groupOf(input.kind) === filter), [filter, state.inputs]);
  const activeOverlays = state.overlays.flatMap((input, index) => input ? [index + 1] : []);
  const defaultTransition = state.transitions.find((transition) => transition.number === 1);
  const quickPlayDuration = defaultTransition
    ? defaultTransition.durationMs === 0 ? defaultTransition.kind : ptBR.inputs.transitionDuration((defaultTransition.durationMs / 1000).toFixed(1))
    : null;
  const fadeMs = defaultTransition?.kind === 'Fade' ? defaultTransition.durationMs : 500;
  const fadeDuration = ptBR.inputs.transitionDuration((fadeMs / 1000).toFixed(1));

  const tactile = () => { void Haptics.selectionAsync().catch(() => undefined); };
  const fire = (name: string, params?: Record<string, string | number | boolean>, haptic = false) => {
    if (haptic) tactile();
    void call(name, params).catch(() => undefined);
  };
  const selectPreview = (input: TakeInput) => fire('PreviewInput', { input: inputRef(input) });
  const cutDirect = (input: TakeInput) => {
    tactile();
    fire('CutDirect', { input: inputRef(input) });
  };

  const filters: Filter[] = ['all', 'camera', 'screen', 'media', 'other'];
  return (
    <ScreenShell
      title={ptBR.inputs.title}
      contentContainerStyle={styles.screenContent}
      footerContent={(
        <View style={styles.overlayFooter} accessibilityLabel={ptBR.inputs.overlays}>
          {state.overlays.map((overlay, index) => {
            const number = index + 1;
            const active = !!overlay;
            return (
              <TButton
                key={number}
                label={ptBR.inputs.overlayShortLabel(number)}
                variant={active ? 'primary' : 'secondary'}
                compact
                disabled={!canControl || (!active && !state.preview)}
                accessibilityLabel={active ? ptBR.inputs.turnOverlayOff(number) : ptBR.inputs.setOverlay(number)}
                accessibilityState={{ selected: active, disabled: !canControl || (!active && !state.preview) }}
                onPress={() => fire(active ? `OverlayInput${number}Out` : `OverlayInput${number}In`, active || !state.preview ? undefined : { input: inputRef(state.preview) })}
                style={styles.overlayButton}
              />
            );
          })}
          <TButton
            label={ptBR.inputs.ftb}
            variant={state.ftb ? 'danger' : 'secondary'}
            compact
            icon={<Icon name="fade" size={15} color={state.ftb ? colors.danger : colors.textButton} />}
            accessibilityLabel={state.ftb ? ptBR.inputs.deactivateFtb : ptBR.inputs.activateFtb}
            accessibilityState={{ selected: state.ftb, disabled: !canControl }}
            disabled={!canControl}
            onPress={() => fire('FadeToBlack', undefined, true)}
            style={styles.ftbButton}
          />
        </View>
      )}
    >
      {state.streaming ? (
        <View style={styles.livePill} accessibilityLabel={ptBR.inputs.liveAccessibility}>
          <View style={styles.liveDot} />
          <Text style={styles.liveText}>{ptBR.inputs.live}</Text>
        </View>
      ) : null}

      {status !== 'connected' ? <InlineAlert message={status === 'reconnecting' ? ptBR.connection.reconnecting : ptBR.common.connectionRequired} warning={status === 'reconnecting'} /> : null}
      {status === 'connected' && !hasPermission('inputs') ? <InlineAlert message={ptBR.inputs.permissionsNeeded} warning /> : null}

      <View style={styles.monitorRow} accessibilityLabel={ptBR.inputs.previewProgram}>
        <PreviewFrame input={state.preview} mode="preview" snapshotUri={snapshots.preview} />
        <PreviewFrame input={state.program} mode="program" snapshotUri={snapshots.program} overlays={activeOverlays} ftb={state.ftb} />
      </View>

      <View style={styles.transitionSection}>
        <SectionLabel>{ptBR.inputs.transitions}</SectionLabel>
        <View style={styles.transitionRow}>
          <TButton
            label={ptBR.inputs.quickPlay}
            accessibilityLabel={quickPlayDuration ? `${ptBR.inputs.quickPlay}, ${quickPlayDuration}` : ptBR.inputs.quickPlay}
            variant="success"
            style={styles.quickButton}
            disabled={!canControl}
            onPress={() => fire('QuickPlay', undefined, true)}
          />
          <TButton label={ptBR.inputs.cut} variant="secondary" style={styles.cutButton} disabled={!canControl} onPress={() => fire('Cut', undefined, true)} />
          <TButton label={ptBR.inputs.fade} variant="primary" style={styles.fadeButton} disabled={!canControl} onPress={() => fire('Fade', { duration: fadeMs }, true)} />
        </View>
        <Text style={styles.transitionHint}>{quickPlayDuration ? `${ptBR.inputs.quickPlay} · ${quickPlayDuration}  |  ` : ''}{ptBR.inputs.fade} · {fadeDuration}</Text>
      </View>

      <View style={styles.inputsSection}>
        <SectionLabel>{ptBR.inputs.inputList}</SectionLabel>
        <View style={styles.filters} accessibilityRole="tablist">
          {filters.map((value) => {
            const active = filter === value;
            return (
              <Pressable
                key={value}
                accessibilityRole="tab"
                accessibilityState={{ selected: active }}
                onPress={() => setFilter(value)}
                accessibilityLabel={ptBR.inputs.filters[value]}
                hitSlop={4}
                style={[styles.filterChip, active && styles.filterChipActive]}
              >
                <Text style={[styles.filterText, active && styles.filterTextActive]}>{ptBR.inputs.filters[value]}</Text>
                <Text style={[styles.filterCount, active && styles.filterTextActive]}>{state.inputs.filter((input) => value === 'all' || groupOf(input.kind) === value).length}</Text>
              </Pressable>
            );
          })}
        </View>

        <Text style={styles.tapHelp}>{ptBR.inputs.tapPreviewStatus}</Text>
        {!state.inputs.length ? (
          <EmptyState title={ptBR.inputs.noInputs} body={ptBR.common.noData} icon="connection" />
        ) : !filteredInputs.length ? (
          <EmptyState title={ptBR.inputs.noFilteredInputs} body={ptBR.inputs.tapPreview} icon="connection" />
        ) : (
          <View style={styles.inputGrid}>
            {filteredInputs.map((input) => (
              <InputCard
                key={input.id}
                input={input}
                snapshotUri={inputSnapshot(input, snapshots)}
                disabled={!canControl}
                onPreview={() => selectPreview(input)}
                onCut={() => cutDirect(input)}
              />
            ))}
          </View>
        )}
      </View>
    </ScreenShell>
  );
}

const styles = StyleSheet.create({
  screenContent: { paddingTop: spacing.md, paddingBottom: spacing.xxl },
  livePill: { minHeight: 32, alignSelf: 'flex-end', paddingHorizontal: 10, borderRadius: radius.pill, borderWidth: 1, borderColor: colors.liveBorder, backgroundColor: colors.liveBackground, flexDirection: 'row', alignItems: 'center', gap: 7 },
  liveDot: { width: 8, height: 8, borderRadius: 4, backgroundColor: colors.live },
  liveText: { color: colors.white, fontFamily: typography.bold, fontSize: 10, letterSpacing: 0.7 },
  monitorRow: { flexDirection: 'row', gap: 10 },
  transitionSection: { gap: spacing.sm },
  transitionRow: { flexDirection: 'row', gap: spacing.sm },
  quickButton: { flex: 1.1, minHeight: 56 },
  cutButton: { flex: 0.9, minHeight: 56 },
  fadeButton: { flex: 1, minHeight: 56 },
  transitionHint: { color: colors.textSecondary, fontFamily: typography.mono, fontSize: 10 },
  overlayFooter: { flexDirection: 'row', gap: 5 },
  overlayButton: { flex: 1, minWidth: 0, paddingHorizontal: 4 },
  ftbButton: { flex: 1.2, minWidth: 0, paddingHorizontal: 5 },
  inputsSection: { gap: spacing.md },
  filters: { flexDirection: 'row', gap: 6, flexWrap: 'wrap' },
  filterChip: { minHeight: 36, paddingHorizontal: 12, flexDirection: 'row', alignItems: 'center', gap: 7, justifyContent: 'center', borderRadius: radius.pill, borderWidth: 1, borderColor: colors.borderStrong, backgroundColor: colors.chip },
  filterChipActive: { borderColor: colors.accent, backgroundColor: colors.selected },
  filterText: { color: colors.textSecondary, fontFamily: typography.medium, fontSize: 11 },
  filterCount: { color: colors.textTertiary, fontFamily: typography.mono, fontSize: 10 },
  filterTextActive: { color: colors.accentStrong },
  tapHelp: { color: colors.textSecondary, fontFamily: typography.body, fontSize: 12, lineHeight: 17 },
  inputGrid: { flexDirection: 'row', flexWrap: 'wrap', gap: 8 },
});
