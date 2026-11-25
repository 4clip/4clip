import QtQuick
import QtQuick.Layouts
import FourclipUi

// Aviso da aba Bíblia quando a versão da leitura não está neste computador (preset de outro
// computador, versão removida): "Baixar agora", desligado sem internet (a lista de versões é a
// última gravada e o download falharia), com o motivo embaixo.
Rectangle {
    id: card

    required property var versions
    property string versionId
    property string abbreviation

    implicitHeight: content.implicitHeight + 24
    radius: Theme.radiusCard
    color: Theme.warningBg
    border.color: Theme.warningBorder

    ColumnLayout {
        id: content
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        anchors.margins: 12
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                Layout.fillWidth: true
                text: qsTr("A versão %1 não está neste computador.").arg(card.abbreviation || card.versionId)
                color: Theme.warningText
                font.family: Theme.sans
                font.pixelSize: 13
                font.weight: Font.DemiBold
                wrapMode: Text.WordWrap
            }
            TButton {
                implicitHeight: 36
                enabled: !card.versions.catalogOffline
                text: qsTr("Baixar agora")
                onClicked: card.versions.download(card.versionId)
            }
        }
        Text {
            Layout.fillWidth: true
            visible: card.versions.catalogOffline
            text: qsTr("Sem internet: dá para baixar quando o 4clip se conectar.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
    }
}
