import { CameraView, type PermissionResponse } from 'expo-camera';
import { Linking, Text, View } from 'react-native';
import { t } from '../../i18n';
import { colors } from '../../theme/tokens';
import { Card } from '../../components/Card';
import { Icon } from '../../components/Icon';
import { TButton } from '../../components/TButton';
import { styles } from './styles';

interface QrTabProps {
  permission: PermissionResponse | null;
  requestPermission: () => void;
  onScanned: (event: { data: string }) => void;
}

export function QrTab({ permission, requestPermission, onScanned }: QrTabProps) {
  const cameraDenied = permission !== null && !permission.granted;
  return (
    <Card style={styles.qrCard}>
      {permission?.granted ? (
        <View style={styles.cameraFrame} accessibilityRole="image" accessibilityLabel={t.connection.qrAim}>
          <CameraView style={styles.cameraAbsolute} facing="back" barcodeScannerSettings={{ barcodeTypes: ['qr'] }} onBarcodeScanned={onScanned} />
          <View pointerEvents="none" style={styles.scanFrame}>
            <View style={[styles.corner, styles.cornerTL]} /><View style={[styles.corner, styles.cornerTR]} />
            <View style={[styles.corner, styles.cornerBL]} /><View style={[styles.corner, styles.cornerBR]} />
          </View>
        </View>
      ) : (
        <View style={styles.cameraPlaceholder}>
          <Icon name="qr" size={38} color={colors.textSecondary} />
          <Text style={styles.qrHelp}>{cameraDenied ? t.errors.camera_denied : t.connection.qrPermission}</Text>
          {cameraDenied && permission.canAskAgain
            ? <TButton label={t.connection.grantCamera} variant="primary" onPress={requestPermission} />
            : null}
          {cameraDenied ? <TButton label={t.connection.openSettings} variant="secondary" onPress={() => void Linking.openSettings()} /> : null}
          {!cameraDenied ? <TButton label={t.connection.grantCamera} variant="primary" onPress={requestPermission} /> : null}
        </View>
      )}
      <Text style={styles.qrHelp}>{t.connection.qrAim}</Text>
      <Text style={styles.qrHelp}>{t.connection.qrSetup}</Text>
    </Card>
  );
}
