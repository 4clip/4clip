pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import FourclipUi

// Linha de botões de escolha única (os segmentos do mockup AddBible: "Por referência / Por
// palavra", o modelo e o lugar da referência). `options`: [{id, name}]; `chosen(id)` ao clicar.
RowLayout {
    id: root

    property var options: []
    property string current: ""
    signal chosen(string id)

    spacing: 6

    Repeater {
        model: root.options

        TChoiceButton {
            required property var modelData
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            text: modelData.name
            chosen: root.current === modelData.id
            Accessible.checkable: true
            Accessible.checked: chosen
            onClicked: root.chosen(modelData.id)
        }
    }
}
