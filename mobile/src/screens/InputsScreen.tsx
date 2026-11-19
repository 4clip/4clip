import { useEffect, useMemo, useRef, useState } from 'react';
import * as Haptics from 'expo-haptics';
import { Pressable, StyleSheet, Text, View } from 'react-native';
import type { InputKind, TakeInput } from '../api/protocol';
import { inputRef } from '../api/protocol';
import { useTakeStore } from '../store/useTakeStore';
import { ptBR } from '../i18n/pt-BR';
import { colors, radius, spacing, typography } from '../theme/tokens';
import { PreviewFrame } from '../components/PreviewFrame';
import { TallyBadge } from '../components/TallyBadge';
import { Card } from '../components/Card';
import { EmptyState, InlineAlert, ScreenShell, SectionLabel } from '../components/ScreenShell';
import { Icon } from '../components/Icon';
import { TButton } from '../components/TButton';

type Filter = 'all' | 'camera' | 'screen' | 'media' | 'other';

function groupOf(kind: InputKind): Exclude<Filter, 'all'> {
  if (kind === 'camera') return 'camera';
  if (kind === 'screen') return 'screen';
  if (kind === 'video' || kind === 'image' || kind === 'list') return 'media';
  return 'other';
}

function formatElapsed(milliseconds: number): string {
  const totalSeconds = Math.max(0, Math.floor(milliseconds / 1000));
  const hours = Math.floor(totalSeconds / 3600);
  const minutes = Math.floor((totalSeconds % 3600) / 60);
  const seconds = totalSeconds % 60;
  return hours > 0
    ? `${String(hours).padStart(2, '0')}:${String(minutes).padStart(2, '0')}:${String(seconds).padStart(2, '0')}`
    : `${String(minutes).padStart(2, '0')}:${String(seconds).padStart(2, '0')}`;
}

export function InputsScreen() {
  const state = useTakeStore((store) => store.state);
  const status = useTakeStore((store) => store.status);
  const hasPermission = useTakeStore((store) => store.hasPermission);
  const call = useTakeStore((store) => store.call);
  const [filter, setFilter] = useState<Filter>('all');
  const [elapsed, setElapsed] = useState('00:00');
  const streamingAt = useRef<number | null>(null);
  const canControl = status === 'connected' && hasPermission('inputs');

  useEffect(() => {
    if (!state.streaming) {
      streamingAt.current = null;
      // Keep the timer ready for the next session; it is hidden while not streaming.
      // eslint-disable-next-line react-hooks/set-state-in-effect
      setElapsed('00:00');
      return;
    }
    if (streamingAt.current === null) streamingAt.current = Date.now();
    const update = () => setElapsed(formatElapsed(Date.now() - (streamingAt.current ?? Date.now())));
    update();
    const timer = setInterval(update, 1000);
    return () => clearInterval(timer);
  }, [state.streaming]);

  const filteredInputs = useMemo(() => filter === 'all' ? state.inputs : state.inputs.filter((input) => groupOf(input.kind) === filter), [filter, state.inputs]);
  const activeOverlays = state.overlays.flatMap((input, index) => input ? [index + 1] : []);
  const defaultTransition = state.transitions.find((transition) => transition.number === 1);
  const quickPlayDuration = defaultTransition
    ? defaultTransition.durationMs === 0 ? defaultTransition.kind : ptBR.inputs.transitionDuration((defaultTransition.durationMs / 1000).toFixed(1))
    : null;
  const fadeDuration = ptBR.inputs.transitionDuration('0.5');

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
    <ScreenShell title={ptBR.inputs.title} contentContainerStyle={styles.screenContent}>
      {state.streaming ? (
        <View style={styles.livePill} accessibilityLabel={ptBR.inputs.liveAccessibility(elapsed)}>
          <View style={styles.liveDot} />
          <Text style={styles.liveText}>{ptBR.inputs.live}</Text>
          <Text style={styles.liveTimer}>{elapsed}</Text>
        </View>
      ) : null}

      {status !== 'connected' ? <InlineAlert message={status === 'reconnecting' ? ptBR.connection.reconnecting : ptBR.common.connectionRequired} warning={status === 'reconnecting'} /> : null}
      {status === 'connected' && !hasPermission('inputs') ? <InlineAlert message={ptBR.inputs.permissionsNeeded} warning /> : null}

      <View style={styles.monitorRow} accessibilityLabel={ptBR.inputs.previewProgram}>
        <PreviewFrame input={state.preview} mode="preview" />
        <PreviewFrame input={state.program} mode="program" overlays={activeOverlays} ftb={state.ftb} />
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
          <TButton label={ptBR.inputs.fade} variant="primary" style={styles.fadeButton} disabled={!canControl} onPress={() => fire('Fade', { duration: 500 }, true)} />
        </View>
        {quickPlayDuration ? <Text style={styles.transitionHint}>{ptBR.inputs.quickPlay} · {quickPlayDuration}  |  {ptBR.inputs.fade} · {fadeDuration}</Text> : null}
      </View>

      <Card style={styles.overlayCard}>
        <View style={styles.sectionHeading}>
          <SectionLabel>{ptBR.inputs.overlays}</SectionLabel>
          <TButton
            label={ptBR.inputs.ftb}
            variant={state.ftb ? 'danger' : 'secondary'}
            compact
            icon={<Icon name="fade" size={16} color={state.ftb ? colors.danger : colors.textButton} />}
            accessibilityLabel={state.ftb ? ptBR.inputs.deactivateFtb : ptBR.inputs.activateFtb}
            accessibilityState={{ selected: state.ftb, disabled: !canControl }}
            disabled={!canControl}
            onPress={() => fire('FadeToBlack', undefined, true)}
          />
        </View>
        <View style={styles.overlayRow}>
          {state.overlays.map((overlay, index) => {
            const number = index + 1;
            const active = !!overlay;
            const label = ptBR.inputs.overlayLabel(number, active ? overlay.name : null);
            return (
              <TButton
                key={number}
                label={label}
                variant={active ? 'primary' : 'secondary'}
                compact
                disabled={!canControl || (!active && !state.preview)}
                accessibilityLabel={active ? ptBR.inputs.turnOverlayOff(number) : ptBR.inputs.setOverlay(number)}
                onPress={() => fire(active ? `OverlayInput${number}Out` : `OverlayInput${number}In`, active || !state.preview ? undefined : { input: inputRef(state.preview) })}
                style={styles.overlayButton}
              />
            );
          })}
        </View>
      </Card>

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
                style={[styles.filterChip, active && styles.filterChipActive]}
              >
                <Text style={[styles.filterText, active && styles.filterTextActive]}>{ptBR.inputs.filters[value]}</Text>
              </Pressable>
            );
          })}
        </View>

        {!state.inputs.length ? (
          <EmptyState title={ptBR.inputs.noInputs} body={ptBR.common.noData} icon="connection" />
        ) : !filteredInputs.length ? (
          <EmptyState title={ptBR.inputs.noFilteredInputs} body={ptBR.inputs.tapPreview} icon="connection" />
        ) : (
          <View style={styles.inputGrid}>
            {filteredInputs.map((input) => (
              <View key={input.id} style={styles.inputCard}>
                <Pressable
                  accessibilityRole="button"
                  accessibilityLabel={`${input.name}, ${ptBR.inputs.tally[input.state]}. ${ptBR.inputs.tapPreview}`}
                  disabled={!canControl}
                  onPress={() => selectPreview(input)}
                  style={styles.inputSelect}
                >
                  <View style={styles.inputNameRow}>
                    <Text style={styles.inputNumber}>{String(input.number).padStart(2, '0')}</Text>
                    <View style={styles.inputNameWrap}>
                      <Text numberOfLines={1} style={styles.inputName}>{input.name}</Text>
                      <Text style={styles.inputKind}>{ptBR.inputs.kindLabels[input.kind]}</Text>
                    </View>
                  </View>
                  <TallyBadge state={input.state} />
                </Pressable>
                <TButton label={ptBR.inputs.cutDirect} compact variant="secondary" disabled={!canControl} onPress={() => cutDirect(input)} style={styles.directCut} />
              </View>
            ))}
          </View>
        )}
      </View>
    </ScreenShell>
  );
}

const styles = StyleSheet.create({
  screenContent: { paddingTop: spacing.md, paddingBottom: spacing.xxl },
  livePill: { minHeight: 32, alignSelf: 'flex-end', paddingHorizontal: 10, borderRadius: radius.pill, borderWidth: 1, borderColor: '#7A2E2E', backgroundColor: colors.liveBackground, flexDirection: 'row', alignItems: 'center', gap: 7 },
  liveDot: { width: 8, height: 8, borderRadius: 4, backgroundColor: colors.live },
  liveText: { color: colors.white, fontFamily: typography.bold, fontSize: 10, letterSpacing: 0.7 },
  liveTimer: { color: colors.text, fontFamily: typography.mono, fontSize: 10 },
  monitorRow: { flexDirection: 'row', gap: 10 },
  transitionSection: { gap: spacing.sm },
  transitionRow: { flexDirection: 'row', gap: spacing.sm },
  quickButton: { flex: 1.1, minHeight: 56 },
  cutButton: { flex: 0.9, minHeight: 56 },
  fadeButton: { flex: 1, minHeight: 56 },
  transitionHint: { color: colors.textSecondary, fontFamily: typography.mono, fontSize: 10 },
  overlayCard: { padding: spacing.md, gap: spacing.sm },
  sectionHeading: { flexDirection: 'row', alignItems: 'center', justifyContent: 'space-between', gap: 8 },
  overlayRow: { flexDirection: 'row', gap: 7 },
  overlayButton: { flex: 1, minWidth: 0, paddingHorizontal: 3 },
  inputsSection: { gap: spacing.md },
  filters: { flexDirection: 'row', gap: 6, flexWrap: 'wrap' },
  filterChip: { minHeight: 36, paddingHorizontal: 12, justifyContent: 'center', borderRadius: radius.pill, borderWidth: 1, borderColor: colors.borderStrong, backgroundColor: '#1E2128' },
  filterChipActive: { borderColor: colors.accent, backgroundColor: colors.selected },
  filterText: { color: colors.textSecondary, fontFamily: typography.medium, fontSize: 11 },
  filterTextActive: { color: colors.accentStrong },
  inputGrid: { flexDirection: 'row', flexWrap: 'wrap', gap: 8 },
  inputCard: { width: '48%', minHeight: 126, borderRadius: radius.md, borderWidth: 1, borderColor: colors.border, backgroundColor: colors.surface, padding: 9, gap: 8 },
  inputSelect: { flex: 1, minHeight: 58, justifyContent: 'space-between', gap: 8 },
  inputNameRow: { flexDirection: 'row', gap: 7, alignItems: 'center' },
  inputNumber: { color: colors.textSecondary, fontFamily: typography.mono, fontSize: 11 },
  inputNameWrap: { flex: 1, minWidth: 0, gap: 2 },
  inputName: { color: colors.text, fontFamily: typography.semibold, fontSize: 12 },
  inputKind: { color: colors.textSecondary, fontFamily: typography.body, fontSize: 10, textTransform: 'capitalize' },
  directCut: { minHeight: 40 },
});
