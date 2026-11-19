import { useState } from 'react';
import { ScrollView, StyleSheet, Text, View } from 'react-native';
import { useTakeStore } from '../store/useTakeStore';
import { ptBR } from '../i18n/pt-BR';
import { colors, radius, spacing, typography } from '../theme/tokens';
import { Fader } from '../components/Fader';
import { Card } from '../components/Card';
import { EmptyState, InlineAlert, ScreenShell, SectionLabel } from '../components/ScreenShell';
import { Icon } from '../components/Icon';
import { TButton } from '../components/TButton';

export function AudioScreen() {
  const channels = useTakeStore((store) => store.state.audio.channels);
  const buses = useTakeStore((store) => store.state.audio.buses);
  const status = useTakeStore((store) => store.status);
  const hasPermission = useTakeStore((store) => store.hasPermission);
  const call = useTakeStore((store) => store.call);
  const [locked, setLocked] = useState(false);
  const canControl = status === 'connected' && hasPermission('audio');

  const setVolume = (number: number, master: boolean, value: number) => {
    if (!canControl) return;
    const name = master ? 'SetMasterVolume' : 'SetVolume';
    const params: Record<string, string | number | boolean> = master ? { value } : { input: String(number), value };
    void call(name, params).catch(() => undefined);
  };

  const toggleMute = (number: number, master: boolean) => {
    if (!canControl) return;
    void call(master ? 'MasterAudio' : 'Audio', master ? undefined : { input: String(number) }).catch(() => undefined);
  };

  return (
    <ScreenShell title={ptBR.audio.title} contentContainerStyle={styles.screenContent}>
      {status !== 'connected' ? <InlineAlert message={status === 'reconnecting' ? ptBR.connection.reconnecting : ptBR.common.connectionRequired} warning={status === 'reconnecting'} /> : null}
      {status === 'connected' && !hasPermission('audio') ? <InlineAlert message={ptBR.audio.permissionsNeeded} warning /> : null}

      <Card style={styles.lockCard}>
        <View style={styles.lockCopy}>
          <View style={[styles.lockIcon, locked ? styles.lockedIcon : styles.unlockedIcon]}>
            <Icon name={locked ? 'lock' : 'unlock'} size={18} color={locked ? colors.warningText : colors.textButton} />
          </View>
          <View style={styles.lockText}>
            <Text style={styles.lockTitle}>{locked ? ptBR.audio.locked : ptBR.audio.unlocked}</Text>
            <Text style={styles.lockHint}>{locked ? ptBR.audio.lockHelp : ptBR.audio.unlockHelp}</Text>
          </View>
        </View>
        <TButton
          label={locked ? ptBR.audio.unlock : ptBR.audio.lock}
          accessibilityLabel={locked ? ptBR.audio.unlock : ptBR.audio.lock}
          accessibilityState={{ selected: locked }}
          variant={locked ? 'secondary' : 'danger'}
          icon={<Icon name={locked ? 'unlock' : 'lock'} size={16} color={locked ? colors.textButton : colors.warningText} />}
          onPress={() => setLocked((current) => !current)}
        />
      </Card>

      {buses.length ? (
        <View style={styles.busSection}>
          <SectionLabel>{ptBR.audio.buses}</SectionLabel>
          <View style={styles.busList}>
            {buses.map((bus) => (
              <View key={bus.bus} style={[styles.busChip, !bus.active && styles.busInactive]}>
                <View style={[styles.busDot, { backgroundColor: bus.active ? colors.success : colors.textTertiary }]} />
                <Text style={[styles.busName, !bus.active && styles.busNameInactive]}>{bus.name || ptBR.audio.busName(bus.bus)}</Text>
              </View>
            ))}
          </View>
        </View>
      ) : null}

      <View style={styles.mixerHeader}>
        <SectionLabel>{ptBR.audio.mixer}</SectionLabel>
        <Text style={styles.channelCount}>{channels.length}</Text>
      </View>

      {channels.length ? (
        <ScrollView
          horizontal
          showsHorizontalScrollIndicator={false}
          contentContainerStyle={styles.channelList}
          accessibilityLabel={ptBR.audio.mixer}
        >
          {channels.map((channel) => (
            <Fader
              key={`${channel.number}:${channel.name}`}
              channel={channel}
              locked={locked || !canControl}
              onValue={(value) => setVolume(channel.number, channel.master, value)}
              onFinish={() => undefined}
              onToggleMute={() => toggleMute(channel.number, channel.master)}
            />
          ))}
        </ScrollView>
      ) : (
        <EmptyState title={ptBR.audio.noChannels} body={ptBR.common.noData} icon="audio" />
      )}

      {locked ? (
        <View style={styles.lockNotice}>
          <Icon name="lock" size={15} color={colors.warningText} />
          <Text style={styles.lockNoticeText}>{ptBR.audio.locked}</Text>
        </View>
      ) : null}
    </ScreenShell>
  );
}

const styles = StyleSheet.create({
  screenContent: { paddingTop: spacing.md, paddingHorizontal: 0, paddingBottom: spacing.xxl },
  lockCard: { marginHorizontal: spacing.lg, padding: spacing.md, gap: spacing.md },
  lockCopy: { flexDirection: 'row', alignItems: 'flex-start', gap: 10 },
  lockIcon: { width: 36, height: 36, borderRadius: 10, alignItems: 'center', justifyContent: 'center' },
  lockedIcon: { backgroundColor: colors.warningBackground },
  unlockedIcon: { backgroundColor: colors.chip },
  lockText: { flex: 1, gap: 3 },
  lockTitle: { color: colors.text, fontFamily: typography.semibold, fontSize: 13 },
  lockHint: { color: colors.textSecondary, fontFamily: typography.body, fontSize: 11, lineHeight: 16 },
  busSection: { paddingHorizontal: spacing.lg, gap: spacing.sm },
  busList: { flexDirection: 'row', gap: 7, flexWrap: 'wrap' },
  busChip: { minHeight: 32, paddingHorizontal: 9, borderRadius: radius.pill, borderWidth: 1, borderColor: colors.successBorder, backgroundColor: colors.successBackground, flexDirection: 'row', alignItems: 'center', gap: 6 },
  busInactive: { borderColor: colors.borderStrong, backgroundColor: colors.chip },
  busDot: { width: 7, height: 7, borderRadius: 4 },
  busName: { color: colors.success, fontFamily: typography.medium, fontSize: 11 },
  busNameInactive: { color: colors.textSecondary },
  mixerHeader: { paddingHorizontal: spacing.lg, flexDirection: 'row', alignItems: 'center', justifyContent: 'space-between' },
  channelCount: { color: colors.textSecondary, fontFamily: typography.mono, fontSize: 11 },
  channelList: { paddingHorizontal: spacing.lg, gap: 9, paddingBottom: 2 },
  lockNotice: { marginHorizontal: spacing.lg, minHeight: 36, paddingHorizontal: 10, borderRadius: radius.md, backgroundColor: colors.warningBackground, flexDirection: 'row', alignItems: 'center', gap: 8 },
  lockNoticeText: { color: colors.warningText, fontFamily: typography.medium, fontSize: 11 },
});
