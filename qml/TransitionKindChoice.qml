pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Escolha do tipo de transição em botões lado a lado (Cut, Fade, Merge, Wipe, Stinger: nomes do
// vMix, não traduzidos). `extraChoices` entra antes dos tipos, ex.: "Padrão" na transição do input.
RowLayout {
    id: choice

    property string current
    // [{ id, name }] antes dos tipos; o id vai em `chosen`.
    property var extraChoices: []
    signal chosen(string kind)

    readonly property var choices: extraChoices.concat(App.transitions.kinds.map(kind => ({ id: kind, name: kind })))

    spacing: 6
    Accessible.role: Accessible.Grouping
    Accessible.name: qsTr("Tipo de transição")

    Repeater {
        model: choice.choices

        TChoiceButton {
            required property var modelData
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            leftPadding: 4
            rightPadding: 4
            text: modelData.name
            chosen: choice.current === modelData.id
            onClicked: choice.chosen(modelData.id)
        }
    }
}
