pragma ComponentBehavior: Bound

import QtQuick

// Abas em forma de botões (painel de propriedades). Clicar troca currentIndex.
Flow {
    id: bar

    property var labels: []
    property int currentIndex: 0

    spacing: 6

    Repeater {
        model: bar.labels

        delegate: TButton {
            required property string modelData
            required property int index
            readonly property bool current: index === bar.currentIndex

            implicitHeight: 32
            leftPadding: 10
            rightPadding: 10
            textSize: 12
            text: modelData
            fill: current ? Theme.selected : Theme.button
            stroke: current ? Theme.accent : Theme.fieldBorder
            ink: current ? Theme.selectedText : Theme.textButton
            Accessible.role: Accessible.PageTab
            onClicked: bar.currentIndex = index
        }
    }
}
