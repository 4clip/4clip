import { Image, Pressable, StyleSheet, Text, View } from 'react-native';
import type { FourclipInput } from '../api/protocol';
import type { IconName } from './Icon';
import { t } from '../i18n';
import { colors, radius, typography } from '../theme/tokens';
import { Icon } from './Icon';

const kinds: Record<FourclipInput['kind'], { icon: IconName; background: string }> = {
  camera: { icon: 'camera', background: colors.videoCamera },
  screen: { icon: 'screen', background: colors.videoScreen },
  network: { icon: 'wifi', background: colors.videoNetwork },
  stream: { icon: 'wifi', background: colors.videoNetwork },
  video: { icon: 'video', background: colors.videoMedia },
  image: { icon: 'image', background: colors.videoImage },
  list: { icon: 'video', background: colors.videoMedia },
  slides: { icon: 'image', background: colors.videoOther },
  title: { icon: 'image', background: colors.videoTitle },
  browser: { icon: 'screen', background: colors.videoOther },
  plugin: { icon: 'plugin', background: colors.videoPlugin },
};

const tallyPalette = {
  program: { border: colors.live, badge: colors.liveLabel },
  preview: { border: colors.preview, badge: colors.previewLabel },
  off: { border: colors.border, badge: null },
} as const;

interface InputCardProps {
  input: FourclipInput;
  width: number;
  snapshotUri?: string;
  disabled: boolean;
  onPreview: () => void;
}

/** Card compacto da grade: tocar manda ao preview; o corte fica nos botões CUT e AUTO da tela. */
export function InputCard({ input, width, snapshotUri, disabled, onPreview }: InputCardProps) {
  const presentation = kinds[input.kind];
  const tally = tallyPalette[input.state];
  return (
    <Pressable
      accessibilityRole="button"
      accessibilityLabel={`${input.number} ${input.name}, ${t.inputs.tally[input.state]}`}
      accessibilityHint={t.inputs.tapPreview}
      accessibilityState={{ disabled, selected: input.state === 'preview' }}
      disabled={disabled}
      onPress={onPreview}
      style={({ pressed }) => [styles.card, { width, borderColor: tally.border, opacity: disabled ? 0.55 : pressed ? 0.8 : 1 }]}
    >
      <View style={[styles.thumb, { backgroundColor: presentation.background }]}>
        {snapshotUri ? <Image source={{ uri: snapshotUri }} style={StyleSheet.absoluteFill} resizeMode="cover" /> : <Icon name={presentation.icon} size={22} color={colors.textButton} />}
        <View style={styles.number}><Text style={styles.numberText}>{input.number}</Text></View>
        {tally.badge ? <View style={[styles.badge, { backgroundColor: tally.badge }]}><Text style={styles.badgeText}>{t.inputs.tallyShort[input.state]}</Text></View> : null}
      </View>
      <Text numberOfLines={1} style={styles.name}>{input.name}</Text>
    </Pressable>
  );
}

const styles = StyleSheet.create({
  card: { overflow: 'hidden', borderRadius: radius.md, borderWidth: 2, backgroundColor: colors.surface },
  thumb: { width: '100%', aspectRatio: 16 / 10, alignItems: 'center', justifyContent: 'center' },
  number: { position: 'absolute', top: 4, left: 4, minWidth: 20, height: 20, paddingHorizontal: 4, borderRadius: 5, backgroundColor: colors.overlayTagBackground, alignItems: 'center', justifyContent: 'center' },
  numberText: { color: colors.text, fontFamily: typography.mono, fontSize: 11 },
  badge: { position: 'absolute', top: 4, right: 4, height: 20, paddingHorizontal: 5, borderRadius: 5, justifyContent: 'center' },
  badgeText: { color: colors.white, fontFamily: typography.bold, fontSize: 9, letterSpacing: 0.5 },
  name: { paddingHorizontal: 7, paddingVertical: 7, color: colors.text, fontFamily: typography.medium, fontSize: 12 },
});
