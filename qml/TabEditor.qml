pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Edição de uma aba: nome, cor, ordem, excluir e os inputs que ficam nela.
ColumnLayout {
    id: editor

    property string groupKey: ""
    // Lista de abas reativa: renomear, mover, apagar e abrir outro preset atualizam aqui.
    readonly property var options: App.groups.options
    readonly property int row: options.findIndex(option => option.id === editor.groupKey)
    readonly property var group: row >= 0 ? options[row] : null
    // "Todos", ou uma chave que não existe mais (aba apagada, outro preset aberto).
    readonly property bool isAll: group === null
    // Muda a cada mudança de quem está em qual aba, para reler isMember/colorsOf.
    property int revision: 0
    signal removed

    spacing: 16

    Connections {
        target: App.groupLibrary
        function onMembershipChanged() { editor.revision++ }
    }
    Connections {
        target: App.groups
        function onModelReset() { editor.revision++ }
    }

    ConfirmDialog {
        id: confirmRemove
        title: qsTr("Excluir a aba “%1”?").arg(editor.group ? editor.group.name : "")
        message: qsTr("Os inputs continuam no projeto; só saem desta aba.")
        confirmText: qsTr("Excluir aba")
        onConfirmed: {
            App.groupLibrary.remove(editor.groupKey)
            editor.removed()
        }
    }

    Text {
        Layout.fillWidth: true
        visible: editor.isAll
        text: qsTr("A aba “Todos” é fixa e sempre mostra todos os inputs. Escolha outra aba para montar o grupo.")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 13
        wrapMode: Text.WordWrap
    }

    TabIdentityFields {
        Layout.fillWidth: true
        visible: !editor.isAll
        groupKey: editor.groupKey
        groupName: editor.group ? editor.group.name : ""
        groupColor: editor.group ? editor.group.color : "transparent"
        canMoveUp: editor.row > 0
        canMoveDown: editor.row >= 0 && editor.row < editor.options.length - 1
        onRemoveRequested: confirmRemove.open()
    }

    TabMembers {
        Layout.fillWidth: true
        groupKey: editor.isAll ? "" : editor.groupKey
        revision: editor.revision
    }
}
