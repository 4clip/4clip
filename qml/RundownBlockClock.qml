import QtQuick
import QtQuick.Controls

// Hora marcada do bloco: o relógio abre o campo; com hora marcada, ela aparece ao lado.
// Na hora, o primeiro item do bloco vai ao ar sozinho (a regra está no App.rundown).
Row {
    id: root

    property int blockId: 0
    property string blockName
    property string fixedTime

    readonly property bool marked: fixedTime.length > 0

    spacing: 4

    Item {
        id: button
        anchors.verticalCenter: parent.verticalCenter
        implicitWidth: 18
        implicitHeight: 18
        Accessible.role: Accessible.Button
        Accessible.name: root.marked ? qsTr("Hora marcada do bloco %1: %2").arg(root.blockName).arg(root.fixedTime)
                                     : qsTr("Marcar a hora do bloco %1").arg(root.blockName)
        Accessible.onPressAction: edit.startEditing()

        ClockIcon {
            anchors.centerIn: parent
            size: 12
            color: root.marked ? Theme.accentText : (hover.hovered ? Theme.textSecondary : Theme.textTertiary)
        }
        HoverHandler {
            id: hover
            cursorShape: Qt.PointingHandCursor
        }
        TapHandler {
            onTapped: edit.startEditing()
        }
        ToolTip.visible: hover.hovered && !edit.editing
        ToolTip.delay: 500
        ToolTip.text: qsTr("Hora marcada: na hora, o primeiro item do bloco vai ao ar sozinho. Apague o horário para tirar.")
    }

    RundownInlineEdit {
        id: edit
        anchors.verticalCenter: parent.verticalCenter
        visible: root.marked || editing
        text: root.fixedTime
        mono: true
        color: Theme.accentText
        pixelSize: 11
        maximumLength: 5
        accessibleName: qsTr("Hora marcada do bloco %1").arg(root.blockName)
        onCommitted: value => App.rundown.details.setBlockStartTime(root.blockId, value)
    }
}
