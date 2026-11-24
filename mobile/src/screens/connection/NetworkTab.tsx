import { useState } from 'react';
import { Alert, Pressable, Text, TextInput, View } from 'react-native';
import type { KnownAiro } from '../../storage/airoStorage';
import { languageTag, t } from '../../i18n';
import { colors } from '../../theme/tokens';
import { EmptyState } from '../../components/ScreenShell';
import { Icon } from '../../components/Icon';
import { styles } from './styles';

export type NetworkAiro = KnownAiro & { discovered?: boolean; known?: boolean; compatible?: boolean };

interface NetworkTabProps {
  airos: NetworkAiro[];
  onSelect: (airo: NetworkAiro) => void;
  onForget: (airo: KnownAiro) => void;
  onRename: (airo: KnownAiro, name: string) => void;
}

export function NetworkTab({ airos, onSelect, onForget, onRename }: NetworkTabProps) {
  return (
    <View style={styles.networkList}>
      <View style={styles.networkStatus}>
        <Icon name="refresh" size={15} color={colors.textSecondary} />
        <Text style={styles.helpText}>{t.connection.networkSearching}</Text>
      </View>
      {airos.length ? airos.map((airo) => (
        <KnownAiroRow key={`${airo.host}:${airo.port}`} airo={airo} onSelect={onSelect} onForget={onForget} onRename={onRename} />
      )) : <EmptyState title={t.connection.networkEmpty} body={t.connection.networkHint} />}
      <Text style={styles.helpText}>{t.connection.networkHint}</Text>
    </View>
  );
}

interface KnownAiroRowProps extends Pick<NetworkTabProps, 'onSelect' | 'onForget' | 'onRename'> {
  airo: NetworkAiro;
}

function KnownAiroRow({ airo, onSelect, onForget, onRename }: KnownAiroRowProps) {
  const [editing, setEditing] = useState(false);
  const [draft, setDraft] = useState(airo.name);
  const forget = () => Alert.alert(t.connection.forgetTitle, t.connection.forgetMessage, [
    { text: t.common.cancel, style: 'cancel' },
    { text: t.connection.forgetAiro, style: 'destructive', onPress: () => onForget(airo) },
  ]);
  const saveName = () => {
    const name = draft.trim();
    if (!name) return;
    onRename(airo, name);
    setEditing(false);
  };
  const incompatible = airo.discovered && airo.compatible === false;

  return (
    <View style={styles.airoRow}>
      <Pressable accessibilityRole="button" accessibilityLabel={`${airo.name}, ${airo.host}`} accessibilityState={{ disabled: incompatible }} disabled={incompatible} onPress={() => onSelect(airo)} style={styles.airoSelect}>
        <View style={styles.airoRowIcon}><Icon name="computer" size={21} color={colors.textButton} /></View>
        <View style={styles.airoRowText}>
          <Text style={styles.airoName} numberOfLines={1}>{airo.name || t.connection.noKnownAiro}</Text>
          <Text style={styles.address}>{airo.host}:{airo.port}</Text>
          <Text style={styles.airoNote}>{incompatible ? t.connection.incompatibleVersion : airo.discovered ? t.connection.foundOnNetwork : new Date(airo.lastUsed).toLocaleDateString(languageTag)}</Text>
        </View>
        <View style={styles.connectTag}><Text style={styles.connectTagText}>{incompatible ? t.connection.incompatibleVersion : airo.discovered ? t.connection.connectAiro : t.connection.usedAiro}</Text></View>
      </Pressable>
      {airo.known ? editing ? <View style={styles.renameEditor}>
        <Text style={styles.helpText}>{t.connection.renameHint}</Text>
        <TextInput accessibilityLabel={t.connection.renameAiro} autoFocus value={draft} onChangeText={setDraft} style={styles.renameInput} returnKeyType="done" onSubmitEditing={saveName} />
        <View style={styles.airoActionButtons}>
          <Pressable accessibilityRole="button" accessibilityState={{ disabled: !draft.trim() }} disabled={!draft.trim()} onPress={saveName} style={styles.actionButton}><Text style={styles.renameAction}>{t.connection.renameSave}</Text></Pressable>
          <Pressable accessibilityRole="button" accessibilityLabel={t.connection.renameCancel} onPress={() => setEditing(false)} style={styles.actionButton}><Text style={styles.secondaryAction}>{t.connection.renameCancel}</Text></Pressable>
        </View>
      </View> : <View style={styles.airoActionButtons}>
        <Pressable accessibilityRole="button" accessibilityState={{ disabled: false }} onPress={() => { setDraft(airo.name); setEditing(true) }} style={styles.actionButton}><Text style={styles.renameAction}>{t.connection.renameAiro}</Text></Pressable>
        <Pressable accessibilityRole="button" accessibilityState={{ disabled: false }} onPress={forget} style={styles.actionButton}><Text style={styles.forgetAction}>{t.connection.forgetAiro}</Text></Pressable>
      </View> : null}
    </View>
  );
}
