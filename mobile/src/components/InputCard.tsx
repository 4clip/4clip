import { Image, Pressable, StyleSheet, Text, View } from 'react-native';
import type { FourclipInput } from '../api/protocol';
import type { IconName } from './Icon';
import { t } from '../i18n';
import { colors, radius, typography } from '../theme/tokens';
import { TallyBadge } from './TallyBadge';
import { TButton } from './TButton';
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

interface InputCardProps {
  input: FourclipInput;
  snapshotUri?: string;
  disabled: boolean;
  onPreview: () => void;
  onCut: () => void;
}

export function InputCard({ input, snapshotUri, disabled, onPreview, onCut }: InputCardProps) {
  const presentation = kinds[input.kind];
  return (
    <View style={styles.card}>
      <Pressable
        accessibilityRole="button"
        accessibilityLabel={`${input.name}, ${t.inputs.tally[input.state]}. ${t.inputs.tapPreview}`}
        accessibilityState={{ disabled, selected: input.state === 'preview' }}
        disabled={disabled}
        onPress={onPreview}
        style={[styles.preview, { backgroundColor: presentation.background }]}
      >
        {snapshotUri ? <Image source={{ uri: snapshotUri }} style={StyleSheet.absoluteFill} resizeMode="cover" /> : null}
        {!snapshotUri ? <Icon name={presentation.icon} size={28} color={colors.textButton} /> : null}
        <View style={styles.inputNumber}><Text style={styles.numberText}>{input.number}</Text></View>
        <View style={styles.tally}><TallyBadge state={input.state} /></View>
      </Pressable>
      <View style={styles.infoRow}>
        <View style={styles.nameWrap}>
          <Text numberOfLines={1} style={styles.name}>{input.name}</Text>
          <Text numberOfLines={1} style={styles.kind}>{t.inputs.kindLabels[input.kind]}</Text>
        </View>
        <TButton label={t.inputs.cutShort} accessibilityLabel={t.inputs.cutInput(input.name)} compact variant="danger" disabled={disabled} onPress={onCut} style={styles.cut} />
      </View>
    </View>
  );
}

const styles = StyleSheet.create({
  card: { width: '48%', overflow: 'hidden', borderRadius: radius.md, borderWidth: 1, borderColor: colors.border, backgroundColor: colors.surface },
  preview: { width: '100%', aspectRatio: 16 / 9, alignItems: 'center', justifyContent: 'center' },
  inputNumber: { position: 'absolute', top: 6, left: 6, minWidth: 24, height: 24, paddingHorizontal: 4, borderRadius: 5, backgroundColor: colors.background, alignItems: 'center', justifyContent: 'center' },
  numberText: { color: colors.text, fontFamily: typography.mono, fontSize: 11 },
  tally: { position: 'absolute', top: 6, right: 6 },
  infoRow: { minHeight: 56, paddingHorizontal: 8, paddingVertical: 6, flexDirection: 'row', alignItems: 'center', gap: 6 },
  nameWrap: { flex: 1, minWidth: 0, gap: 2 },
  name: { color: colors.text, fontFamily: typography.semibold, fontSize: 12 },
  kind: { color: colors.textSecondary, fontFamily: typography.body, fontSize: 10 },
  cut: { minWidth: 48, minHeight: 44, paddingHorizontal: 5 },
});
