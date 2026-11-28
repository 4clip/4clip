import QtQuick

// Texto que vira campo com duplo clique (nome do bloco, horário, duração). Enter confirma,
// Esc ou clicar fora cancela. Quem usa decide o que fazer com o texto em `committed`.
Item {
    id: root

    property string text
    property bool mono: false
    property bool editable: true
    property color color: Theme.text
    property int pixelSize: 12
    property int weight: Font.Normal
    property string accessibleName
    // Limite de caracteres do campo (o padrão do TextInput: sem limite prático).
    property int maximumLength: 32767
    // Filtro do que pode ser digitado (nulo: qualquer texto).
    property alias validator: field.validator

    signal committed(string text)

    readonly property bool editing: field.visible

    implicitWidth: editing ? Math.max(48, field.contentWidth + 12) : label.implicitWidth
    implicitHeight: 20

    function startEditing() {
        field.text = root.text
        field.visible = true
        field.forceActiveFocus()
        field.selectAll()
    }

    Text {
        id: label
        anchors.fill: parent
        visible: !root.editing
        text: root.text
        color: root.color
        font.family: root.mono ? Theme.mono : Theme.sans
        font.pixelSize: root.pixelSize
        font.weight: root.weight
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight

        HoverHandler {
            enabled: root.editable
            cursorShape: Qt.IBeamCursor
        }
        TapHandler {
            enabled: root.editable
            onDoubleTapped: root.startEditing()
        }
    }

    Rectangle {
        anchors.fill: parent
        visible: root.editing
        radius: 4
        color: Theme.field
        border.color: Theme.accentText
    }

    TextInput {
        id: field
        visible: false
        anchors.fill: parent
        anchors.leftMargin: 5
        anchors.rightMargin: 5
        verticalAlignment: TextInput.AlignVCenter
        color: Theme.text
        selectionColor: Theme.accent
        selectedTextColor: Theme.textOnPrimary
        font.family: root.mono ? Theme.mono : Theme.sans
        font.pixelSize: root.pixelSize
        selectByMouse: true
        clip: true
        maximumLength: root.maximumLength
        Accessible.name: root.accessibleName
        onAccepted: {
            visible = false
            root.committed(text)
        }
        onActiveFocusChanged: if (!activeFocus) visible = false
        Keys.onEscapePressed: visible = false
    }
}
