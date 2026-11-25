pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import FourclipUi

// "LEITURAS DE HOJE · fila do evento, na ordem" (mockup AddBible): a fila da leitura do preset
// (hub.queue). Na janela Bíblia (`manageQueue`), cada item abre, sobe, desce e sai da fila (a
// leitura atual não sai). No formulário, a fila do preset só aparece; as passagens acrescentadas
// ali (`pending`, [{label}]) entram ao clicar "Adicionar input" e podem sair antes disso.
ColumnLayout {
    id: root

    required property var hub
    property var pending: []
    property string addLabel: ""
    property bool manageQueue: false
    signal addClicked()
    signal pendingRemoved(int index)

    spacing: 8

    component IconButton: TButton {
        implicitWidth: 36
        implicitHeight: 36
        leftPadding: 0
        rightPadding: 0
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 6

        Text {
            text: qsTr("LEITURAS DE HOJE")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11
            font.weight: Font.Bold
            font.letterSpacing: 1.2
        }
        Text {
            Layout.fillWidth: true
            text: qsTr("· fila do evento, na ordem")
            color: Theme.textTertiary
            font.family: Theme.sans
            font.pixelSize: 11
            elide: Text.ElideRight
        }
        TButton {
            implicitHeight: 36
            visible: root.addLabel.length > 0
            text: qsTr("Adicionar %1").arg(root.addLabel)
            onClicked: root.addClicked()
        }
    }

    Text {
        Layout.fillWidth: true
        visible: root.hub.queue.count === 0 && root.pending.length === 0
        text: qsTr("Nenhuma leitura na fila.")
        color: Theme.textTertiary
        font.family: Theme.sans
        font.pixelSize: 12
    }

    Repeater {
        model: root.hub.queue

        QueueRow {
            id: item
            required property int index
            required property string reference
            // Os papéis "detail" e "current" vão direto às propriedades do QueueRow.
            required detail
            required current
            Layout.fillWidth: true
            position: item.index + 1
            title: item.reference

            IconButton {
                visible: root.manageQueue
                text: qsTr("Abrir")
                implicitWidth: 64
                onClicked: root.hub.openQueued(item.index)
            }
            IconButton {
                visible: root.manageQueue
                enabled: item.index > 0
                text: "↑"
                Accessible.name: qsTr("Subir %1 na fila").arg(item.reference)
                onClicked: root.hub.moveInQueue(item.index, item.index - 1)
            }
            IconButton {
                visible: root.manageQueue
                enabled: item.index < root.hub.queue.count - 1
                text: "↓"
                Accessible.name: qsTr("Descer %1 na fila").arg(item.reference)
                onClicked: root.hub.moveInQueue(item.index, item.index + 1)
            }
            IconButton {
                visible: root.manageQueue
                enabled: !item.current
                text: "×"
                Accessible.name: qsTr("Tirar %1 da fila").arg(item.reference)
                onClicked: root.hub.removeFromQueue(item.index)
            }
        }
    }

    Repeater {
        model: root.pending

        QueueRow {
            id: added
            required property int index
            required property var modelData
            Layout.fillWidth: true
            position: root.hub.queue.count + added.index + 1
            title: added.modelData.label || ""
            detail: qsTr("Entra na fila ao adicionar o input")

            IconButton {
                text: "×"
                Accessible.name: qsTr("Tirar %1 da fila").arg(added.modelData.label || "")
                onClicked: root.pendingRemoved(added.index)
            }
        }
    }

    // Só no formulário: na janela Bíblia o operador já está vendo a fila.
    Text {
        Layout.fillWidth: true
        visible: !root.manageQueue
        text: qsTr("A fila também aparece na janela Bíblia, para quem estiver operando.")
        color: Theme.textTertiary
        font.family: Theme.sans
        font.pixelSize: 11
        wrapMode: Text.WordWrap
    }
}
