pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Alvo de um atalho de input: a posição na grade (vale em qualquer preset) ou um input
// específico (só no preset aberto). No overlay, a outra opção é o input do preview.
FormField {
    id: field

    property bool overlay: false
    property int number: 1
    property int input: -1

    readonly property bool specific: input >= 0
    readonly property int gridPositions: 20

    signal numberPicked(int value)
    signal inputPicked(int value)

    label: qsTr("Input alvo")

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        TChoiceButton {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            text: field.overlay ? qsTr("O do preview") : qsTr("Posição na grade")
            chosen: !field.specific
            onClicked: field.inputPicked(-1)
        }
        TChoiceButton {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            text: qsTr("Input específico")
            chosen: field.specific
            enabled: App.inputs.count > 0
            // Começa pelo input do preview (ou o primeiro da grade); a lista abaixo troca.
            onClicked: field.inputPicked(App.switcher.previewId >= 0 ? App.switcher.previewId : inputBox.valueAt(0))
        }
    }

    TComboBox {
        visible: !field.overlay && !field.specific
        Layout.fillWidth: true
        model: Array.from({ length: field.gridPositions }, (_, i) => ({ id: i + 1, name: qsTr("%1º input da grade").arg(i + 1) }))
        currentIndex: count > 0 ? indexOfValue(field.number) : -1
        Accessible.name: qsTr("Posição na grade")
        onActivated: field.numberPicked(currentValue)
    }

    TComboBox {
        id: inputBox
        visible: field.specific
        Layout.fillWidth: true
        model: App.inputs
        textRole: "name"
        valueRole: "inputId"
        currentIndex: count > 0 ? indexOfValue(field.input) : -1
        displayText: currentIndex < 0 ? qsTr("Escolha um input") : currentText
        Accessible.name: qsTr("Input do atalho")
        onActivated: field.inputPicked(currentValue)
    }
}
