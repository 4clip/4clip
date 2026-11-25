import QtQuick
import QtQuick.Layouts
import FourclipUi

// Um item da fila "LEITURAS DE HOJE": posição, referência, detalhe e os botões do item
// (conteúdo padrão, à direita). `current` realça a leitura que está sendo lida.
Rectangle {
    id: row

    property int position: 0
    property string title
    property string detail
    property bool current: false
    default property alias actions: buttons.data

    implicitHeight: Math.max(48, content.implicitHeight + 16)
    radius: Theme.radiusControl
    color: current ? Theme.selected : Theme.card
    border.color: current ? Theme.accent : Theme.cardBorder

    RowLayout {
        id: content
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.rightMargin: 8
        spacing: 10

        Text {
            Layout.preferredWidth: 20
            text: String(row.position)
            color: row.current ? Theme.accentText : Theme.textSecondary
            font.family: Theme.mono
            font.pixelSize: 12
            font.weight: Font.Bold
            horizontalAlignment: Text.AlignHCenter
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2
            Text {
                Layout.fillWidth: true
                text: row.title
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 13
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }
            Text {
                Layout.fillWidth: true
                visible: row.detail.length > 0
                text: row.detail
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 11
                elide: Text.ElideRight
            }
        }
        RowLayout {
            id: buttons
            spacing: 4
        }
    }
}
