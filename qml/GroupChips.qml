pragma ComponentBehavior: Bound

import QtQuick

// Abas de um input como botões liga/desliga (um input pode estar em várias abas).
Flow {
    id: chips

    property InputDraftState form

    spacing: 6

    function toggle(key) {
        const groups = form.value("groups", []).slice()
        const at = groups.indexOf(key)
        if (at >= 0)
            groups.splice(at, 1)
        else
            groups.push(key)
        form.set("groups", groups)
    }

    Repeater {
        model: App.groups.options

        delegate: TButton {
            required property var modelData
            readonly property bool member: chips.form.value("groups", []).indexOf(modelData.id) >= 0

            implicitHeight: 30
            textSize: 12
            text: modelData.name
            fill: member ? Theme.selected : Theme.button
            stroke: member ? Theme.accent : Theme.fieldBorder
            ink: member ? Theme.selectedText : Theme.textButton
            Accessible.name: (member ? qsTr("Tirar da aba %1") : qsTr("Pôr na aba %1")).arg(modelData.name)
            onClicked: chips.toggle(modelData.id)
        }
    }
}
