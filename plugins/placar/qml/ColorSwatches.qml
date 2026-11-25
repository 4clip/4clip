pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import FourclipUi

// As 12 cores fixas do time (controller.teamColors: dado do jogo, não do tema) e "Outra cor",
// que abre um campo para o hex ("#1D4ED8"). `current`: a cor escolhida em hex.
ColumnLayout {
    id: root

    required property var controller
    property var colors: []
    property string current: ""
    property string groupName: ""
    signal chosen(string color)

    spacing: 8

    Flow {
        Layout.fillWidth: true
        spacing: 8
        Accessible.role: Accessible.Grouping
        Accessible.name: root.groupName

        Repeater {
            model: root.colors

            Rectangle {
                id: swatch
                required property var modelData
                readonly property bool isChosen: Qt.colorEqual(modelData.color, root.current)

                width: 36
                height: 36
                radius: 18
                color: modelData.color
                border.color: isChosen ? Theme.swatchRing : Theme.fieldBorder
                border.width: isChosen ? 3 : 1
                activeFocusOnTab: true
                Accessible.role: Accessible.RadioButton
                Accessible.name: modelData.label
                Accessible.checked: isChosen
                Keys.onSpacePressed: root.chosen(swatch.modelData.color)

                TapHandler { onTapped: root.chosen(swatch.modelData.color) }
                Rectangle {
                    anchors.fill: parent
                    anchors.margins: -4
                    radius: width / 2
                    color: "transparent"
                    border.color: Theme.accentText
                    border.width: 2
                    visible: swatch.activeFocus
                }
            }
        }

        TChoiceButton {
            text: qsTr("Outra cor")
            chosen: otherField.visible
            onClicked: otherField.visible = !otherField.visible
        }
    }

    TTextField {
        id: otherField
        Layout.fillWidth: true
        visible: false
        mono: true
        placeholderText: "#1D4ED8"
        Accessible.name: qsTr("Outra cor")
        // Enter ou sair do campo; texto que não é cor não muda nada.
        onEditingFinished: {
            const hex = root.controller.normalizedColor(text)
            if (hex.length > 0)
                root.chosen(hex)
        }
    }
}
