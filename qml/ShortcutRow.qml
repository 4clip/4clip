import QtQuick
import QtQuick.Layouts

// Uma linha da lista de atalhos: teclas, função, alvo, escopo e as ações de editar e remover.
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
            Layout.preferredWidth: 150
            Layout.fillHeight: true

            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: Math.min(parent.width, keysLabel.implicitWidth + 16)
                height: 26
                radius: 6
                color: Theme.field
                border.color: row.shortcut.conflict ? Theme.warning : Theme.fieldBorder

                Text {
                    id: keysLabel
                    anchors.centerIn: parent
                    width: Math.min(implicitWidth, parent.parent.width - 16)
                    text: row.shortcut.keysText || ""
                    color: Theme.text
                    font.family: Theme.mono
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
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
