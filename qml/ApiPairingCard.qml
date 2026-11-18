import QtQuick
import QtQuick.Layouts

// Parear app mobile (mockup ApiWebsocket). Etapa 5 (próxima rodada): QR code e código de
// 6 dígitos para o app Take Remoto. Até lá o cartão aparece desligado, sem código falso.
ApiCard {
    id: card

    readonly property int qrSize: 170

    title: qsTr("Parear app mobile")
    description: qsTr("No app Take Remoto, toque em “Conectar” e aponte a câmera para o código.")
    contentSpacing: 12
    enabled: false
    opacity: 0.45

    Rectangle {
        Layout.alignment: Qt.AlignHCenter
        implicitWidth: card.qrSize
        implicitHeight: card.qrSize
        radius: Theme.radiusControl
        color: Theme.field
        border.color: Theme.fieldBorder

        Text {
            anchors.fill: parent
            anchors.margins: 16
            text: qsTr("O código de pareamento chega numa próxima versão.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
    }

    TButton {
        Layout.alignment: Qt.AlignHCenter
        implicitHeight: 36
        text: qsTr("Gerar código")
    }
}
