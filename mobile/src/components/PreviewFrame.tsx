import { StyleSheet, Text, View } from 'react-native';
import type { TakeInput } from '../api/protocol';
import { ptBR } from '../i18n/pt-BR';
import { Icon, type IconName } from './Icon';
import { colors, radius, typography } from '../theme/tokens';

export interface SnapshotSource {
  getSnapshot(inputId: number): Promise<string | null>;
}

export class EmptySnapshotSource implements SnapshotSource {
  async getSnapshot(): Promise<null> {
    return null;
  }
}

interface PreviewFrameProps {
  input: TakeInput | null;
  mode: 'preview' | 'program';
  overlays?: number[];
  ftb?: boolean;
}

const kindPresentation: Record<string, { icon: IconName; background: string }> = {
  camera: { icon: 'camera', background: colors.videoCamera },
  screen: { icon: 'screen', background: colors.videoScreen },
  network: { icon: 'wifi', background: colors.videoNetwork },
  video: { icon: 'video', background: colors.videoMedia },
  image: { icon: 'image', background: colors.videoImage },
  plugin: { icon: 'plugin', background: colors.videoPlugin },
  list: { icon: 'video', background: colors.videoMedia },
  slides: { icon: 'image', background: colors.videoOther },
  title: { icon: 'image', background: colors.videoTitle },
  browser: { icon: 'screen', background: colors.videoOther },
};

export function PreviewFrame({ input, mode, overlays = [], ftb = false }: PreviewFrameProps) {
  const accent = mode === 'program' ? colors.live : colors.preview;
  const presentation = input ? kindPresentation[input.kind] ?? kindPresentation.plugin : kindPresentation.plugin;
  return (
    <View style={styles.container} accessibilityLabel={`${mode === 'program' ? ptBR.common.program : ptBR.common.preview}: ${input?.name ?? (mode === 'program' ? ptBR.inputs.programEmpty : ptBR.inputs.previewEmpty)}`}>
      <View style={[styles.frame, { borderColor: accent, backgroundColor: input ? presentation.background : colors.surfaceRaised }]}>
        {input ? <Icon name={presentation.icon} size={25} color={colors.textButton} /> : null}
        <Text numberOfLines={2} style={styles.frameLabel}>{input?.name ?? (mode === 'program' ? ptBR.inputs.programEmpty : ptBR.inputs.previewEmpty)}</Text>
        {mode === 'program' && overlays.length > 0 ? (
          <View style={styles.overlays}>
            {overlays.map((number) => <Text key={number} style={styles.overlayTag}>{ptBR.inputs.overlayLabel(number, null)}</Text>)}
          </View>
        ) : null}
        {mode === 'program' && ftb ? <View style={styles.ftb}><Text style={styles.ftbText}>{ptBR.inputs.ftb.toUpperCase()}</Text></View> : null}
      </View>
      <Text numberOfLines={1} style={styles.caption}>
        {input ? `${input.number} · ${input.name}` : ptBR.common.noData}
      </Text>
    </View>
  );
}

const styles = StyleSheet.create({
  container: { flex: 1, minWidth: 0, gap: 6 },
  frame: {
    aspectRatio: 16 / 9,
    borderWidth: 2,
    borderRadius: radius.md,
    alignItems: 'center',
    justifyContent: 'center',
    padding: 8,
    gap: 5,
    overflow: 'hidden',
    position: 'relative',
  },
  frameLabel: { color: colors.white, fontFamily: typography.semibold, fontSize: 10, textAlign: 'center' },
  caption: { color: colors.text, fontFamily: typography.medium, fontSize: 12, minHeight: 16 },
  overlays: { position: 'absolute', left: 5, bottom: 5, flexDirection: 'row', gap: 4 },
  overlayTag: { color: colors.accentStrong, backgroundColor: colors.overlayTagBackground, fontFamily: typography.bold, fontSize: 8, paddingHorizontal: 5, paddingVertical: 2, overflow: 'hidden', borderRadius: 4 },
  ftb: { position: 'absolute', inset: 0, backgroundColor: colors.black, justifyContent: 'center', alignItems: 'center' },
  ftbText: { color: colors.textSecondary, fontFamily: typography.bold, fontSize: 8, letterSpacing: 1 },
});
