import { useState } from 'react';
import { Alert, Pressable, Text, TextInput, View } from 'react-native';
import type { KnownTake } from '../../storage/takeStorage';
import { languageTag, t } from '../../i18n';
import { colors } from '../../theme/tokens';
import { EmptyState } from '../../components/ScreenShell';
import { Icon } from '../../components/Icon';
import { styles } from './styles';

export type NetworkTake = KnownTake & { discovered?: boolean; known?: boolean; compatible?: boolean };

interface NetworkTabProps {
  takes: NetworkTake[];
  onSelect: (take: NetworkTake) => void;
  onForget: (take: KnownTake) => void;
  onRename: (take: KnownTake, name: string) => void;
}

export function NetworkTab({ takes, onSelect, onForget, onRename }: NetworkTabProps) {
  return (
    <View style={styles.networkList}>
      <View style={styles.networkStatus}>
        <Icon name="refresh" size={15} color={colors.textSecondary} />
        <Text style={styles.helpText}>{t.connection.networkSearching}</Text>
      </View>
      {takes.length ? takes.map((take) => (
        <KnownTakeRow key={`${take.host}:${take.port}`} take={take} onSelect={onSelect} onForget={onForget} onRename={onRename} />
      )) : <EmptyState title={t.connection.networkEmpty} body={t.connection.networkHint} />}
      <Text style={styles.helpText}>{t.connection.networkHint}</Text>
    </View>
  );
}

interface KnownTakeRowProps extends Pick<NetworkTabProps, 'onSelect' | 'onForget' | 'onRename'> {
  take: NetworkTake;
}

function KnownTakeRow({ take, onSelect, onForget, onRename }: KnownTakeRowProps) {
  const [editing, setEditing] = useState(false);
  const [draft, setDraft] = useState(take.name);
  const forget = () => Alert.alert(t.connection.forgetTitle, t.connection.forgetMessage, [
    { text: t.common.cancel, style: 'cancel' },
    { text: t.connection.forgetTake, style: 'destructive', onPress: () => onForget(take) },
  ]);
  const saveName = () => {
    const name = draft.trim();
    if (!name) return;
    onRename(take, name);
    setEditing(false);
  };
  const incompatible = take.discovered && take.compatible === false;

  return (
    <View style={styles.takeRow}>
      <Pressable accessibilityRole="button" accessibilityLabel={`${take.name}, ${take.host}`} accessibilityState={{ disabled: incompatible }} disabled={incompatible} onPress={() => onSelect(take)} style={styles.takeSelect}>
        <View style={styles.takeRowIcon}><Icon name="computer" size={21} color={colors.textButton} /></View>
        <View style={styles.takeRowText}>
          <Text style={styles.takeName} numberOfLines={1}>{take.name || t.connection.noKnownTake}</Text>
          <Text style={styles.address}>{take.host}:{take.port}</Text>
          <Text style={styles.takeNote}>{incompatible ? t.connection.incompatibleVersion : take.discovered ? t.connection.foundOnNetwork : new Date(take.lastUsed).toLocaleDateString(languageTag)}</Text>
        </View>
        <View style={styles.connectTag}><Text style={styles.connectTagText}>{incompatible ? t.connection.incompatibleVersion : take.discovered ? t.connection.connectTake : t.connection.usedTake}</Text></View>
      </Pressable>
      {take.known ? editing ? <View style={styles.renameEditor}>
        <Text style={styles.helpText}>{t.connection.renameHint}</Text>
        <TextInput accessibilityLabel={t.connection.renameTake} autoFocus value={draft} onChangeText={setDraft} style={styles.renameInput} returnKeyType="done" onSubmitEditing={saveName} />
        <View style={styles.takeActionButtons}>
          <Pressable accessibilityRole="button" accessibilityState={{ disabled: !draft.trim() }} disabled={!draft.trim()} onPress={saveName} style={styles.actionButton}><Text style={styles.renameAction}>{t.connection.renameSave}</Text></Pressable>
          <Pressable accessibilityRole="button" accessibilityLabel={t.connection.renameCancel} onPress={() => setEditing(false)} style={styles.actionButton}><Text style={styles.secondaryAction}>{t.connection.renameCancel}</Text></Pressable>
        </View>
      </View> : <View style={styles.takeActionButtons}>
        <Pressable accessibilityRole="button" accessibilityState={{ disabled: false }} onPress={() => { setDraft(take.name); setEditing(true) }} style={styles.actionButton}><Text style={styles.renameAction}>{t.connection.renameTake}</Text></Pressable>
        <Pressable accessibilityRole="button" accessibilityState={{ disabled: false }} onPress={forget} style={styles.actionButton}><Text style={styles.forgetAction}>{t.connection.forgetTake}</Text></Pressable>
      </View> : null}
    </View>
  );
}
