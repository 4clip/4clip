pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// "NOME" do popover do canal: campo (24 letras), atalhos de um clique ("Púlpito", "Louvor"...),
// a dica de nome comprido e o aviso de nome repetido (só avisa). `edited` sai a cada letra;
// `committed`, ao sair do campo, no Enter ou num atalho.
ColumnLayout {
    id: field

    property string text
    property int exceptRow: -1
    readonly property alias input: nameInput
    signal edited(string text)
    signal committed(string text)

    readonly property string duplicate: App.audioChannels.duplicateName(nameInput.text, exceptRow)
    readonly property int longName: 13

    spacing: 6

    // Sem ligação direta: o que o operador digita quebraria a ligação e o campo ficaria com o
    // nome do canal anterior ao reabrir o popover.
    onTextChanged: nameInput.text = text
    Component.onCompleted: nameInput.text = text

    Text {
        text: qsTr("NOME")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 11
        font.weight: Font.Bold
        font.letterSpacing: 1.2
    }
    TTextField {
        id: nameInput
        Layout.fillWidth: true
        implicitHeight: 34
        maximumLength: App.audioChannels.maxNameLength
        placeholderText: qsTr("Ex.: Púlpito, Mesa de som, Violão")
        Accessible.name: qsTr("Nome do canal")
        onTextEdited: field.edited(text)
        onEditingFinished: field.committed(text)
    }
    Flow {
        Layout.fillWidth: true
        spacing: 4

        Repeater {
            model: [qsTr("Púlpito"), qsTr("Mesa de som"), qsTr("Louvor"), qsTr("Microfone sem fio"),
                    qsTr("Violão"), qsTr("Teclado")]

            TButton {
                required property string modelData
                implicitHeight: 28
                leftPadding: 9
                rightPadding: 9
                textSize: 11
                text: modelData
                onClicked: {
                    nameInput.text = modelData
                    field.edited(modelData)
                    field.committed(modelData)
                }
            }
        }
    }
    Hint {
        visible: nameInput.text.length >= field.longName
        text: qsTr("Nomes curtos cabem melhor na faixa do mixer.")
    }
    Hint {
        visible: field.duplicate.length > 0
        text: qsTr("Já existe um canal com esse nome.")
        color: Theme.warningText
    }

    component Hint: Text {
        Layout.fillWidth: true
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 11
        wrapMode: Text.WordWrap
    }
}
