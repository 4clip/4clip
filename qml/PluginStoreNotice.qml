import QtQuick
import QtQuick.Layouts

// Aviso da loja fora do ar, não configurada ou vazia. Instalar de arquivo continua valendo.
Rectangle {
    id: notice

    property string status
    property string reason

    implicitHeight: content.implicitHeight + 24
    radius: Theme.radiusCard
    color: Theme.frame
    border.color: Theme.cardBorder

    ColumnLayout {
        id: content
        x: 14
        y: 12
        width: parent.width - 28
        spacing: 4

        Text {
            Layout.fillWidth: true
            text: notice.status === "notConfigured" ? qsTr("Loja não configurada")
                 : notice.status === "unavailable" ? qsTr("Loja indisponível")
                 : qsTr("Nenhum plugin para este computador na loja")
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 14
            font.weight: Font.DemiBold
        }
        Text {
            Layout.fillWidth: true
            visible: notice.status === "unavailable" && notice.reason.length > 0
            text: notice.reason
            color: Theme.textSecondary
            font.family: Theme.mono
            font.pixelSize: 11
            wrapMode: Text.WordWrap
        }
        Text {
            Layout.fillWidth: true
            text: qsTr("Você ainda pode instalar um pacote .4clipplugin em Instalados, no botão “Instalar de arquivo…”.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
    }
}
