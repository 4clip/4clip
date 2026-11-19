import { CameraView, type PermissionResponse } from 'expo-camera';
import { Text, View } from 'react-native';
import { ptBR } from '../../i18n/pt-BR';
import { colors } from '../../theme/tokens';
import { Card } from '../../components/Card';
import { Icon } from '../../components/Icon';
import { TButton } from '../../components/TButton';
import { styles } from './styles';

interface QrTabProps {
  permission: PermissionResponse | null;
  requestPermission: () => Promise<PermissionResponse>;
  onScanned: (event: { data: string }) => void;
}

export function QrTab({ permission, requestPermission, onScanned }: QrTabProps) {
  return (
    <Card style={styles.qrCard}>
      {permission?.granted ? (
        <View style={styles.cameraFrame} accessibilityRole="image" accessibilityLabel={ptBR.connection.qrAim}>
          <CameraView style={styles.cameraAbsolute} facing="back" barcodeScannerSettings={{ barcodeTypes: ['qr'] }} onBarcodeScanned={onScanned} />
          <View pointerEvents="none" style={styles.scanFrame}>
            <View style={[styles.corner, styles.cornerTL]} /><View style={[styles.corner, styles.cornerTR]} />
            <View style={[styles.corner, styles.cornerBL]} /><View style={[styles.corner, styles.cornerBR]} />
          </View>
        </View>
      ) : (
        <View style={styles.cameraPlaceholder}>
          <Icon name="qr" size={38} color={colors.textSecondary} />
          <Text style={styles.qrHelp}>{ptBR.connection.qrPermission}</Text>
          <TButton label={ptBR.connection.grantCamera} variant="primary" onPress={() => void requestPermission()} />
        </View>
      )}
      <Text style={styles.qrHelp}>{ptBR.connection.qrAim}</Text>
      <Text style={styles.qrHelp}>{ptBR.connection.qrSetup}</Text>
    </Card>
  );
}
