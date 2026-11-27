import QtQuick
import QtQuick.Layouts

// Janela de edição de um bloco da Programação (lápis do cabeçalho): nome, hora de início, hora
// de fim e "avançar sozinho". As regras estão em App.rundown; cada campo grava sozinho.
RundownEditorFrame {
    id: editor

    property int blockId: 0
    property var details: ({})

    function openFor(id: int) {
        blockId = id
        refresh()
        open()
    }

    // O bloco desfeito (itens desagrupados ou apagados) fecha a janela.
    function refresh() {
        details = blockId > 0 ? App.rundown.details.block(blockId) : ({})
        if (opened && details.blockId === undefined)
            close()
    }

    title: qsTr("Bloco %1").arg(editor.details.name ?? "")
    subtitle: qsTr("Na programação: %1").arg(editor.details.plannedTime ?? "")

    Connections {
        target: App.rundown
        function onChanged() { editor.refresh() }
    }

    FormField {
        Layout.fillWidth: true
        label: qsTr("Nome")

        TTextField {
            Layout.fillWidth: true
            text: editor.details.name ?? ""
            Accessible.name: qsTr("Nome do bloco")
            onEditingFinished: App.rundown.renameBlock(editor.blockId, text)
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 12

        RundownTimeField {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            label: qsTr("Começa às")
            info: qsTr("Na hora, o primeiro item do bloco vai ao ar sozinho. Vazio: segue a programação.")
            placeholder: qsTr("Segue a programação")
            invalidText: qsTr("Use horas e minutos, como 19:30.")
            value: editor.details.startTime ?? ""
            commit: text => App.rundown.details.setBlockStartTime(editor.blockId, text)
        }
        RundownTimeField {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            label: qsTr("Termina às")
            info: qsTr("Na hora, se o bloco ainda estiver no ar, o que vem depois dele vai ao ar. Vazio: o bloco dura o que os itens duram.")
            placeholder: qsTr("Quando os itens acabarem")
            invalidText: qsTr("Use horas e minutos, como 20:30.")
            value: editor.details.endTime ?? ""
            commit: text => App.rundown.details.setBlockEndTime(editor.blockId, text)
        }
    }

    TSwitchRow {
        Layout.fillWidth: true
        title: qsTr("Avançar sozinho")
        info: qsTr("Quando a mídia de um item termina, o próximo do bloco vai ao ar.")
        checked: editor.details.autoAdvance ?? false
        onToggled: checked => App.rundown.setBlockAutoAdvance(editor.blockId, checked)
    }
}
