pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import FourclipUi

// Coluna "Fila do evento" da janela Hinário: os hinos da fila da apresentação principal, o que
// está sendo apresentado marcado, e subir, descer e tirar (PresentationHub; o hino atual não sai).
ColumnLayout {
    id: queue

    required property var hub

    spacing: 8

    Text {
        text: qsTr("FILA DO EVENTO · %1").arg(queue.hub.queue.length)
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 11
        font.weight: Font.Bold
        font.letterSpacing: 1.2
    }
    Text {
        Layout.fillWidth: true
        text: qsTr("Vai no preset. “Próximo hino” (cartão, atalho ou gatilho) segue esta ordem.")
        color: Theme.textTertiary
        font.family: Theme.sans
        font.pixelSize: 11
        wrapMode: Text.WordWrap
    }
    ListView {
        Layout.fillWidth: true
        Layout.fillHeight: true
        clip: true
        spacing: 4
        model: queue.hub.queue
        ScrollBar.vertical: ScrollBar {}

        delegate: Rectangle {
            id: item
            required property var modelData
            width: ListView.view.width
            implicitHeight: 48
            radius: Theme.radiusControl
            color: Theme.card
            border.color: modelData.current ? Theme.program : Theme.cardBorder

            RowLayout {
                anchors.fill: parent
                anchors.margins: 6
                spacing: 4

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0
                    Text {
                        Layout.fillWidth: true
                        text: item.modelData.name ? qsTr("%1 · %2").arg(item.modelData.number).arg(item.modelData.name)
                                                  : qsTr("Hino #%1").arg(item.modelData.id)
                        color: Theme.text
                        font.family: Theme.sans
                        font.pixelSize: 12
                        elide: Text.ElideRight
                    }
                    Text {
                        text: item.modelData.current ? qsTr("Apresentando") : (item.modelData.hymnalName || "")
                        color: item.modelData.current ? Theme.dangerText : Theme.textTertiary
                        font.family: Theme.sans
                        font.pixelSize: 11
                    }
                }
                TButton {
                    implicitWidth: 30; implicitHeight: 30; leftPadding: 0; rightPadding: 0
                    text: "↑"
                    Accessible.name: qsTr("Subir na fila")
                    onClicked: queue.hub.moveInQueue(item.modelData.index, item.modelData.index - 1)
                }
                TButton {
                    implicitWidth: 30; implicitHeight: 30; leftPadding: 0; rightPadding: 0
                    text: "↓"
                    Accessible.name: qsTr("Descer na fila")
                    onClicked: queue.hub.moveInQueue(item.modelData.index, item.modelData.index + 1)
                }
                TButton {
                    implicitWidth: 30; implicitHeight: 30; leftPadding: 0; rightPadding: 0
                    text: "×"
                    enabled: !item.modelData.current
                    Accessible.name: qsTr("Tirar da fila")
                    onClicked: queue.hub.removeFromQueue(item.modelData.index)
                }
            }
        }
    }
}
