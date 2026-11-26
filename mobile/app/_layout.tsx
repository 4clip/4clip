import { useEffect } from 'react';
import { AppState } from 'react-native';
import { useFonts } from 'expo-font';
import { SplashScreen, Stack, useRouter } from 'expo-router';
import { GestureHandlerRootView } from 'react-native-gesture-handler';
import { SafeAreaProvider } from 'react-native-safe-area-context';
import { StatusBar } from 'expo-status-bar';
import {
  Inter_400Regular,
  Inter_500Medium,
  Inter_600SemiBold,
  Inter_700Bold,
} from '@expo-google-fonts/inter';
import { JetBrainsMono_500Medium } from '@expo-google-fonts/jetbrains-mono';
import { activateKeepAwakeAsync, deactivateKeepAwake } from 'expo-keep-awake';
import { ToastBanner } from '../src/components/ToastBanner';
import { useFourclipStore } from '../src/store/useFourclipStore';
import { colors } from '../src/theme/tokens';
import { syncKeepAwake } from '../src/utils/keepAwake';
import { isPairLink } from '../src/pairing/pairLinkRoute';

void SplashScreen.preventAutoHideAsync().catch(() => undefined);

export default function RootLayout() {
  const router = useRouter();
  const status = useFourclipStore((store) => store.status);
  const errorCode = useFourclipStore((store) => store.errorCode);
  const connectByLink = useFourclipStore((store) => store.connectByLink);
  const [fontsLoaded, fontError] = useFonts({
    Inter_400Regular,
    Inter_500Medium,
    Inter_600SemiBold,
    Inter_700Bold,
    JetBrainsMono_500Medium,
  });

  useEffect(() => {
    void useFourclipStore.getState().initialize();
    const initialUrl = async () => {
      const url = await import('expo-linking').then((linking) => linking.getInitialURL());
      if (url && isPairLink(url)) {
        await connectByLink(url);
        router.navigate('/(tabs)/connection');
      }
    };
    void initialUrl();
    const linkSubscription = import('expo-linking').then((linking) =>
      linking.addEventListener('url', ({ url }) => {
        if (isPairLink(url)) {
          void connectByLink(url);
          router.navigate('/(tabs)/connection');
        }
      }),
    );
    const appSubscription = AppState.addEventListener('change', (nextState) => {
      if (nextState === 'active') void useFourclipStore.getState().resumeFromBackground();
      else useFourclipStore.getState().pauseForBackground();
    });
    return () => {
      void linkSubscription.then((subscription) => subscription.remove());
      appSubscription.remove();
      useFourclipStore.getState().stopDiscovery();
    };
  }, [connectByLink, router]);

  useEffect(() => {
    if (fontsLoaded || fontError) void SplashScreen.hideAsync();
  }, [fontError, fontsLoaded]);

  useEffect(() => {
    if (errorCode === 'token_invalid') router.navigate('/(tabs)/connection');
  }, [errorCode, router]);

  useEffect(() => {
    void syncKeepAwake(status, { activate: activateKeepAwakeAsync, deactivate: deactivateKeepAwake });
  }, [status]);

  if (!fontsLoaded && !fontError) return null;

  return (
    <GestureHandlerRootView style={{ flex: 1, backgroundColor: colors.background }}>
      <SafeAreaProvider>
        <StatusBar style="light" />
        <Stack screenOptions={{ headerShown: false, contentStyle: { backgroundColor: colors.background } }}>
          <Stack.Screen name="(tabs)" />
        </Stack>
        <ToastBanner />
      </SafeAreaProvider>
    </GestureHandlerRootView>
  );
}
