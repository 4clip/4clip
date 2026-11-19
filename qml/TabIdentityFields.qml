pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Nome, cor e posição de uma aba, e o botão de excluir.
ColumnLayout {
    id: fields

    property string groupKey
    property string groupName
    property color groupColor
    property bool canMoveUp: false
    property bool canMoveDown: false
    signal removeRequested

    // Aba cujo nome está no campo. O texto não é ligado por binding: assim o que foi digitado
    // e não confirmado é salvo ao trocar de aba (antes de o campo mostrar a outra).
    property string loadedKey: ""

    function nameOf(key) {
        const option = App.groups.options.find(candidate => candidate.id === key)
        return option ? option.name : ""
    }

    // Nome vazio é recusado pelo C++; loadName() mostra de novo o nome que ficou.
    function commitName() {
        if (loadedKey.length > 0 && nameField.text !== nameOf(loadedKey))
            App.groupLibrary.rename(loadedKey, nameField.text)
    }

    function loadName() {
        loadedKey = groupKey
        nameField.text = nameOf(groupKey)
    }

    onGroupKeyChanged: {
        commitName()
        loadName()
    }
    // Renomeada por outro caminho enquanto o campo não está em uso.
    onGroupNameChanged: if (!nameField.activeFocus) loadName()
    Component.onCompleted: loadName()

    spacing: 14

    FormField {
        Layout.fillWidth: true
        label: qsTr("Nome da aba")

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            TTextField {
                id: nameField
                Layout.fillWidth: true
                Accessible.name: qsTr("Nome da aba")
                onEditingFinished: {
                    fields.commitName()
                    fields.loadName()
                }
            }
            TButton {
                implicitWidth: 36
                implicitHeight: 36
                leftPadding: 0
                rightPadding: 0
                text: "↑"
                enabled: fields.canMoveUp
                Accessible.name: qsTr("Mover aba para cima")
                onClicked: App.groupLibrary.move(fields.groupKey, -1)
            }
            TButton {
                implicitWidth: 36
                implicitHeight: 36
                leftPadding: 0
                rightPadding: 0
                text: "↓"
                enabled: fields.canMoveDown
                Accessible.name: qsTr("Mover aba para baixo")
                onClicked: App.groupLibrary.move(fields.groupKey, +1)
            }
            TButton {
                implicitHeight: 36
                text: qsTr("Excluir")
                fill: Theme.dangerBg
                stroke: Theme.dangerBorder
                ink: Theme.dangerText
                onClicked: fields.removeRequested()
            }
        }
    }

    FormField {
        Layout.fillWidth: true
        label: qsTr("Cor")

        Flow {
            Layout.fillWidth: true
            spacing: 10

            Repeater {
                model: App.groupLibrary.palette

                Rectangle {
                    id: swatch
                    required property var modelData
                    readonly property bool chosen: Qt.colorEqual(modelData.color, fields.groupColor)

                    width: 36
                    height: 36
                    radius: 18
                    color: modelData.color
                    border.color: chosen ? Theme.swatchRing : "transparent"
                    border.width: 3
                    activeFocusOnTab: true
                    Accessible.role: Accessible.RadioButton
                    Accessible.name: modelData.name
                    Accessible.checked: chosen
                    Keys.onSpacePressed: App.groupLibrary.setColor(fields.groupKey, modelData.color)

                    TapHandler { onTapped: App.groupLibrary.setColor(fields.groupKey, swatch.modelData.color) }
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
        }
    }
}
