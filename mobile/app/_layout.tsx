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
import { useAiroStore } from '../src/store/useAiroStore';
import { colors } from '../src/theme/tokens';

void SplashScreen.preventAutoHideAsync().catch(() => undefined);

export default function RootLayout() {
  const router = useRouter();
  const status = useAiroStore((store) => store.status);
  const errorCode = useAiroStore((store) => store.errorCode);
  const connectByLink = useAiroStore((store) => store.connectByLink);
  const [fontsLoaded, fontError] = useFonts({
    Inter_400Regular,
    Inter_500Medium,
    Inter_600SemiBold,
    Inter_700Bold,
    JetBrainsMono_500Medium,
  });

  useEffect(() => {
    void useAiroStore.getState().initialize();
    const initialUrl = async () => {
      const url = await import('expo-linking').then((linking) => linking.getInitialURL());
      if (url?.startsWith('airo://pair')) {
        await connectByLink(url);
        router.navigate('/(tabs)/connection');
      }
    };
    void initialUrl();
    const linkSubscription = import('expo-linking').then((linking) =>
      linking.addEventListener('url', ({ url }) => {
        if (url.startsWith('airo://pair')) {
          void connectByLink(url);
          router.navigate('/(tabs)/connection');
        }
      }),
    );
    const appSubscription = AppState.addEventListener('change', (nextState) => {
      if (nextState === 'active') void useAiroStore.getState().resumeFromBackground();
      else useAiroStore.getState().pauseForBackground();
    });
    return () => {
      void linkSubscription.then((subscription) => subscription.remove());
      appSubscription.remove();
      useAiroStore.getState().stopDiscovery();
    };
  }, [connectByLink, router]);

  useEffect(() => {
    if (fontsLoaded || fontError) void SplashScreen.hideAsync();
  }, [fontError, fontsLoaded]);

  useEffect(() => {
    if (errorCode === 'token_invalid') router.navigate('/(tabs)/connection');
  }, [errorCode, router]);

  useEffect(() => {
    if (status === 'connected' || status === 'reconnecting') {
      void activateKeepAwakeAsync('airo-remoto-conectado');
    } else {
      deactivateKeepAwake('airo-remoto-conectado');
    }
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
