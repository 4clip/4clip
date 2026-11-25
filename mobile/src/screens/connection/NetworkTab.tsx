import { useState } from 'react';
import { Alert, Pressable, Text, TextInput, View } from 'react-native';
import type { KnownFourclip } from '../../storage/fourclipStorage';
import { languageTag, t } from '../../i18n';
import { colors } from '../../theme/tokens';
import { EmptyState } from '../../components/ScreenShell';
import { Icon } from '../../components/Icon';
import { styles } from './styles';

export type NetworkFourclip = KnownFourclip & { discovered?: boolean; known?: boolean; compatible?: boolean };

interface NetworkTabProps {
  fourclips: NetworkFourclip[];
  onSelect: (fourclip: NetworkFourclip) => void;
  onForget: (fourclip: KnownFourclip) => void;
  onRename: (fourclip: KnownFourclip, name: string) => void;
}

export function NetworkTab({ fourclips, onSelect, onForget, onRename }: NetworkTabProps) {
  return (
    <View style={styles.networkList}>
      <View style={styles.networkStatus}>
        <Icon name="refresh" size={15} color={colors.textSecondary} />
        <Text style={styles.helpText}>{t.connection.networkSearching}</Text>
      </View>
      {fourclips.length ? fourclips.map((fourclip) => (
        <KnownFourclipRow key={`${fourclip.host}:${fourclip.port}`} fourclip={fourclip} onSelect={onSelect} onForget={onForget} onRename={onRename} />
      )) : <EmptyState title={t.connection.networkEmpty} body={t.connection.networkHint} />}
      <Text style={styles.helpText}>{t.connection.networkHint}</Text>
    </View>
  );
}

interface KnownFourclipRowProps extends Pick<NetworkTabProps, 'onSelect' | 'onForget' | 'onRename'> {
  fourclip: NetworkFourclip;
}

function KnownFourclipRow({ fourclip, onSelect, onForget, onRename }: KnownFourclipRowProps) {
  const [editing, setEditing] = useState(false);
  const [draft, setDraft] = useState(fourclip.name);
  const forget = () => Alert.alert(t.connection.forgetTitle, t.connection.forgetMessage, [
    { text: t.common.cancel, style: 'cancel' },
    { text: t.connection.forgetFourclip, style: 'destructive', onPress: () => onForget(fourclip) },
  ]);
  const saveName = () => {
    const name = draft.trim();
    if (!name) return;
    onRename(fourclip, name);
    setEditing(false);
  };
  const incompatible = fourclip.discovered && fourclip.compatible === false;

  return (
    <View style={styles.fourclipRow}>
      <Pressable accessibilityRole="button" accessibilityLabel={`${fourclip.name}, ${fourclip.host}`} accessibilityState={{ disabled: incompatible }} disabled={incompatible} onPress={() => onSelect(fourclip)} style={styles.fourclipSelect}>
        <View style={styles.fourclipRowIcon}><Icon name="computer" size={21} color={colors.textButton} /></View>
        <View style={styles.fourclipRowText}>
          <Text style={styles.fourclipName} numberOfLines={1}>{fourclip.name || t.connection.noKnownFourclip}</Text>
          <Text style={styles.address}>{fourclip.host}:{fourclip.port}</Text>
          <Text style={styles.fourclipNote}>{incompatible ? t.connection.incompatibleVersion : fourclip.discovered ? t.connection.foundOnNetwork : new Date(fourclip.lastUsed).toLocaleDateString(languageTag)}</Text>
        </View>
        <View style={styles.connectTag}><Text style={styles.connectTagText}>{incompatible ? t.connection.incompatibleVersion : fourclip.discovered ? t.connection.connectFourclip : t.connection.usedFourclip}</Text></View>
      </Pressable>
      {fourclip.known ? editing ? <View style={styles.renameEditor}>
        <Text style={styles.helpText}>{t.connection.renameHint}</Text>
        <TextInput accessibilityLabel={t.connection.renameFourclip} autoFocus value={draft} onChangeText={setDraft} style={styles.renameInput} returnKeyType="done" onSubmitEditing={saveName} />
        <View style={styles.fourclipActionButtons}>
          <Pressable accessibilityRole="button" accessibilityState={{ disabled: !draft.trim() }} disabled={!draft.trim()} onPress={saveName} style={styles.actionButton}><Text style={styles.renameAction}>{t.connection.renameSave}</Text></Pressable>
          <Pressable accessibilityRole="button" accessibilityLabel={t.connection.renameCancel} onPress={() => setEditing(false)} style={styles.actionButton}><Text style={styles.secondaryAction}>{t.connection.renameCancel}</Text></Pressable>
        </View>
      </View> : <View style={styles.fourclipActionButtons}>
        <Pressable accessibilityRole="button" accessibilityState={{ disabled: false }} onPress={() => { setDraft(fourclip.name); setEditing(true) }} style={styles.actionButton}><Text style={styles.renameAction}>{t.connection.renameFourclip}</Text></Pressable>
        <Pressable accessibilityRole="button" accessibilityState={{ disabled: false }} onPress={forget} style={styles.actionButton}><Text style={styles.forgetAction}>{t.connection.forgetFourclip}</Text></Pressable>
      </View> : null}
    </View>
  );
}
