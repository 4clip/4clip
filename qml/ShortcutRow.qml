import QtQuick
import QtQuick.Layouts

// Uma linha da lista de atalhos: teclas ou pad MIDI, função, alvo, escopo e as ações de editar e
// remover. O pad mostra um ponto verde com o aparelho conectado.
Rectangle {
    id: row

    property var shortcut: ({})
    property bool removable: true

    signal editRequested
    signal removeRequested

    implicitHeight: 52
    radius: Theme.radiusControl
    color: hover.hovered ? Theme.card : "transparent"

    HoverHandler { id: hover }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.rightMargin: 6
        spacing: 12

        Item {
            id: keysCell
            Layout.preferredWidth: 200
            Layout.fillHeight: true

            readonly property bool isMidi: (row.shortcut.midiDevice || "").length > 0

            Column {
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width
                spacing: 2

                Rectangle {
                    width: Math.min(keysCell.width, keysLabel.implicitWidth + (keysCell.isMidi ? 30 : 16))
                    height: 26
                    radius: 6
                    color: Theme.field
                    border.color: row.shortcut.conflict ? Theme.warning : Theme.fieldBorder

                    // Pad MIDI: verde com o aparelho conectado agora.
                    Rectangle {
                        visible: keysCell.isMidi
                        anchors.left: parent.left
                        anchors.leftMargin: 9
                        anchors.verticalCenter: parent.verticalCenter
                        width: 7
                        height: 7
                        radius: 3.5
                        color: App.midi.connectedDevices.indexOf(row.shortcut.midiDevice) >= 0 ? Theme.success : Theme.neutralDot
                    }
                    Text {
                        id: keysLabel
                        anchors.left: parent.left
                        anchors.leftMargin: keysCell.isMidi ? 22 : 8
                        anchors.verticalCenter: parent.verticalCenter
                        width: Math.min(implicitWidth, keysCell.width - (keysCell.isMidi ? 30 : 16))
                        text: keysCell.isMidi ? row.shortcut.padText : (row.shortcut.keysText || "")
                        color: Theme.text
                        font.family: Theme.mono
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                    }
                }
                Text {
                    visible: keysCell.isMidi
                    width: parent.width
                    text: row.shortcut.midiDevice || ""
                    color: Theme.textTertiary
                    font.family: Theme.sans
                    font.pixelSize: 11
                    elide: Text.ElideRight
                }
            }
        }

        Text {
            Layout.preferredWidth: 220
            text: row.shortcut.actionLabel || ""
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 13
            font.weight: Font.DemiBold
            elide: Text.ElideRight
        }

        Text {
            Layout.fillWidth: true
            text: row.shortcut.targetText || ""
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            elide: Text.ElideRight
        }

        Text {
            Layout.preferredWidth: 90
            text: row.shortcut.presetScoped ? qsTr("Este preset") : qsTr("Todos")
            color: row.shortcut.presetScoped ? Theme.accentText : Theme.textTertiary
            font.family: Theme.sans
            font.pixelSize: 12
        }

        TButton {
            implicitWidth: 36
            implicitHeight: 36
            leftPadding: 0
            rightPadding: 0
            text: "✎"
            Accessible.name: qsTr("Editar atalho %1").arg(row.shortcut.actionLabel || "")
            onClicked: row.editRequested()
        }
        TButton {
            implicitWidth: 36
            implicitHeight: 36
            leftPadding: 0
            rightPadding: 0
            text: "✕"
            enabled: row.removable
            ink: Theme.dangerText
            Accessible.name: qsTr("Remover atalho %1").arg(row.shortcut.actionLabel || "")
            onClicked: row.removeRequested()
        }
    }
}
