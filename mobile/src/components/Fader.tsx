/* Reanimated worklets mutate shared values; these are intentionally not React refs. */
/* eslint-disable react-hooks/immutability, react-hooks/refs */
import { useEffect, useRef, useState } from 'react';
import { StyleSheet, Text, View } from 'react-native';
import { Gesture, GestureDetector } from 'react-native-gesture-handler';
import Animated, { runOnJS, useAnimatedStyle, useSharedValue } from 'react-native-reanimated';
import type { AudioChannel } from '../api/protocol';
import { FaderLimiter } from '../utils/FaderLimiter';
import { colors, radius, typography } from '../theme/tokens';
import { Icon } from './Icon';
import { TButton } from './TButton';
import { ptBR } from '../i18n/pt-BR';

const TRACK_HEIGHT = 176;

interface FaderProps {
  channel: AudioChannel;
  locked: boolean;
  onValue: (value: number) => void;
  onFinish: (value: number) => void;
  onToggleMute: () => void;
}

export function Fader({ channel, locked, onValue, onFinish, onToggleMute }: FaderProps) {
  const [displayValue, setDisplayValue] = useState(channel.volume);
  const [dragging, setDragging] = useState(false);
  const active = useSharedValue(false);
  const value = useSharedValue(channel.volume);
  const startValue = useSharedValue(channel.volume);
  const onValueRef = useRef(onValue);
  const limiter = useRef<FaderLimiter | null>(null);
  if (!limiter.current) limiter.current = new FaderLimiter((next) => onValueRef.current(next));

  useEffect(() => {
    onValueRef.current = onValue;
  }, [onValue]);

  useEffect(() => {
    if (!active.value) {
      value.value = channel.volume;
      // Mirror the newest server value when the user is not dragging the fader.
      // eslint-disable-next-line react-hooks/set-state-in-effect
      setDisplayValue(channel.volume);
    }
  }, [active, channel.volume, value]);

  useEffect(() => () => limiter.current?.dispose(), []);

  const setDraggingFromGesture = (next: boolean) => setDragging(next);
  const sendChange = (next: number) => {
    setDisplayValue(next);
    limiter.current?.change(next);
  };
  const sendFinal = (next: number) => {
    setDisplayValue(next);
    limiter.current?.finish(next);
    onFinish(next);
  };

  const gesture = Gesture.Pan()
    .enabled(!locked)
    .minDistance(0)
    .onBegin(() => {
      active.value = true;
      startValue.value = value.value;
      runOnJS(setDraggingFromGesture)(true);
    })
    .onUpdate((event) => {
      const next = Math.max(0, Math.min(100, Math.round(startValue.value - event.translationY * 100 / TRACK_HEIGHT)));
      value.value = next;
      runOnJS(sendChange)(next);
    })
    .onFinalize(() => {
      active.value = false;
      runOnJS(sendFinal)(value.value);
      runOnJS(setDraggingFromGesture)(false);
    });

  const fillStyle = useAnimatedStyle(() => ({ height: `${value.value}%` }));
  const thumbStyle = useAnimatedStyle(() => ({ bottom: `${value.value}%` }));
  const changeByAccessibility = (delta: number) => {
    if (locked) return;
    const next = Math.max(0, Math.min(100, displayValue + delta * 2));
    value.value = next;
    setDisplayValue(next);
    limiter.current?.finish(next);
    onFinish(next);
  };

  return (
    <View style={styles.channelCard}>
      <View style={styles.channelHead}>
        <View style={[styles.channelIcon, channel.master && styles.masterIcon]}>
          <Icon name={channel.master ? 'audio' : 'volume'} size={18} color={channel.master ? colors.accentStrong : colors.textButton} />
        </View>
        <View style={styles.channelNameWrap}>
          <Text numberOfLines={1} style={styles.channelName}>{channel.name}</Text>
          <Text numberOfLines={1} style={styles.channelNumber}>{channel.master ? ptBR.audio.master : `${channel.number}`}</Text>
        </View>
      </View>
      <View style={styles.faderContent}>
        <View style={styles.dbColumn}>
          <Text style={[styles.dbValue, channel.muted && styles.mutedText]}>{channel.muted ? ptBR.audio.muteStatus : ptBR.audio.db(channel.volumeDb)}</Text>
          <Text style={styles.scaleLabel}>0</Text>
          <Text style={styles.scaleLabel}>−12</Text>
          <Text style={styles.scaleLabel}>−24</Text>
          <Text style={styles.scaleLabel}>−60</Text>
        </View>
        <GestureDetector gesture={gesture}>
          <Animated.View
            accessible
            accessibilityRole="adjustable"
            accessibilityState={{ disabled: locked }}
            accessibilityLabel={ptBR.audio.channelAccessible(channel.name, displayValue, ptBR.audio.db(channel.volumeDb), channel.muted)}
            accessibilityValue={{ min: 0, max: 100, now: displayValue, text: channel.muted ? ptBR.audio.muteStatus : ptBR.audio.db(channel.volumeDb) }}
            accessibilityActions={[{ name: 'increment', label: ptBR.audio.db(2) }, { name: 'decrement', label: ptBR.audio.db(-2) }]}
            onAccessibilityAction={(event) => changeByAccessibility(event.nativeEvent.actionName === 'increment' ? 1 : -1)}
            style={[styles.track, locked && styles.trackLocked]}
          >
            <View style={styles.trackBase} />
            <Animated.View style={[styles.trackFill, fillStyle, channel.muted && styles.mutedFill]} />
            <Animated.View style={[styles.thumb, thumbStyle, dragging && styles.thumbActive]}>
              <View style={styles.thumbGrip}><View style={styles.gripLine} /><View style={styles.gripLine} /></View>
            </Animated.View>
          </Animated.View>
        </GestureDetector>
      </View>
      <Text style={styles.volumeValue}>{displayValue}</Text>
      <TButton
        label={channel.muted ? ptBR.audio.unmute : ptBR.audio.mute}
        accessibilityLabel={channel.muted ? `${ptBR.audio.unmute}: ${channel.name}` : `${ptBR.audio.mute}: ${channel.name}`}
        variant={channel.muted ? 'danger' : 'secondary'}
        compact
        icon={<Icon name={channel.muted ? 'mute' : 'volume'} size={16} color={channel.muted ? colors.white : colors.textButton} />}
        onPress={onToggleMute}
        style={styles.muteButton}
      />
    </View>
  );
}

const styles = StyleSheet.create({
  channelCard: {
    width: 154,
    minHeight: 354,
    padding: 12,
    borderRadius: radius.lg,
    backgroundColor: colors.surface,
    borderWidth: 1,
    borderColor: colors.border,
    alignItems: 'center',
    gap: 8,
  },
  channelHead: { width: '100%', flexDirection: 'row', alignItems: 'center', gap: 8, minHeight: 42 },
  channelIcon: { width: 34, height: 34, borderRadius: 9, backgroundColor: colors.chip, alignItems: 'center', justifyContent: 'center' },
  masterIcon: { backgroundColor: colors.selected },
  channelNameWrap: { flex: 1, minWidth: 0, gap: 2 },
  channelName: { color: colors.text, fontFamily: typography.semibold, fontSize: 12 },
  channelNumber: { color: colors.textSecondary, fontFamily: typography.mono, fontSize: 10 },
  faderContent: { width: '100%', height: 196, flexDirection: 'row', justifyContent: 'center', alignItems: 'center', gap: 8 },
  dbColumn: { height: TRACK_HEIGHT, justifyContent: 'space-between', alignItems: 'flex-end' },
  dbValue: { color: colors.text, fontFamily: typography.mono, fontSize: 11, minWidth: 40, textAlign: 'right' },
  mutedText: { color: colors.danger },
  scaleLabel: { color: colors.textTertiary, fontFamily: typography.mono, fontSize: 9 },
  track: { width: 44, height: TRACK_HEIGHT, justifyContent: 'flex-end', alignItems: 'center' },
  trackLocked: { opacity: 0.62 },
  trackBase: { position: 'absolute', top: 0, bottom: 0, width: 8, borderRadius: radius.pill, backgroundColor: colors.faderTrack },
  trackFill: { position: 'absolute', bottom: 0, width: 8, borderRadius: radius.pill, backgroundColor: colors.accent },
  mutedFill: { backgroundColor: colors.textTertiary },
  thumb: { position: 'absolute', width: 30, height: 14, marginBottom: -7, borderRadius: 5, backgroundColor: colors.text, borderColor: colors.faderThumbBorder, borderWidth: 1, alignItems: 'center', justifyContent: 'center' },
  thumbActive: { backgroundColor: colors.accentStrong, transform: [{ scale: 1.12 }] },
  thumbGrip: { gap: 2 },
  gripLine: { width: 10, height: 1, backgroundColor: colors.faderGrip },
  volumeValue: { color: colors.text, fontFamily: typography.mono, fontSize: 13, minHeight: 18 },
  muteButton: { width: '100%', marginTop: 'auto' },
});
