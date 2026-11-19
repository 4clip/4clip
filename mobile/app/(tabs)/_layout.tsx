import { Tabs } from 'expo-router';
import { Icon, type IconName } from '../../src/components/Icon';
import { ptBR } from '../../src/i18n/pt-BR';
import { colors, typography } from '../../src/theme/tokens';

const tabIcons: Record<string, IconName> = {
  index: 'inputs',
  audio: 'audio',
  hymnal: 'hymn',
  connection: 'connection',
};

const tabLabels: Record<string, string> = {
  index: ptBR.app.tabs.inputs,
  audio: ptBR.app.tabs.audio,
  hymnal: ptBR.app.tabs.hymnal,
  connection: ptBR.app.tabs.connection,
};

export default function TabsLayout() {
  return (
    <Tabs
      screenOptions={({ route }) => ({
        headerShown: false,
        tabBarHideOnKeyboard: true,
        tabBarActiveTintColor: colors.accentStrong,
        tabBarInactiveTintColor: colors.textSecondary,
        tabBarStyle: {
          height: 70,
          paddingTop: 5,
          paddingBottom: 6,
          backgroundColor: colors.surface,
          borderTopColor: colors.border,
        },
        tabBarLabelStyle: { fontFamily: typography.semibold, fontSize: 10, marginTop: 1 },
        tabBarIcon: ({ color }) => <Icon name={tabIcons[route.name] ?? 'connection'} size={20} color={typeof color === 'string' ? color : colors.textSecondary} />,
        title: tabLabels[route.name] ?? ptBR.app.name,
      })}
    >
      <Tabs.Screen name="index" />
      <Tabs.Screen name="audio" />
      <Tabs.Screen name="hymnal" />
      <Tabs.Screen name="connection" />
    </Tabs>
  );
}
