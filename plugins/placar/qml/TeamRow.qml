import QtQuick
import QtQuick.Layouts
import FourclipUi

// Um time na aba Placar: nome, sigla e o botão da cor (abre as 12 cores e "Outra cor"). Vale na
// hora, até no meio do jogo: nome e sigla com espera de 300 ms depois da última tecla, para não
// gravar o jogo a cada letra. Os campos só seguem o jogo quando não estão com o foco (o operador
// digitando não perde letras).
ColumnLayout {
    id: root

    required property var controller
    property string side: "home"
    property string title: ""
    property var team: ({})
    readonly property int typingDelayMs: 300

    spacing: 8

    function send(color) {
        typing.stop()
        root.controller.setTeam(root.side, nameField.text.trim(), shortField.text.trim().toUpperCase(),
                                color || root.team.color || "")
    }

    function follow() {
        if (!nameField.activeFocus)
            nameField.text = root.team.name || ""
        if (!shortField.activeFocus)
            shortField.text = root.team.short || ""
    }

    onTeamChanged: follow()
    Component.onCompleted: follow()

    Timer {
        id: typing
        interval: root.typingDelayMs
        onTriggered: root.send("")
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 6

        FormField {
            Layout.fillWidth: true
            label: root.title

            TTextField {
                id: nameField
                Layout.fillWidth: true
                Accessible.name: qsTr("Nome do time %1").arg(root.title)
                onTextEdited: typing.restart()
                onEditingFinished: {
                    if (typing.running)
                        root.send("")
                    root.follow()
                }
            }
        }
        FormField {
            Layout.preferredWidth: 70
            label: qsTr("Sigla")

            TTextField {
                id: shortField
                Layout.fillWidth: true
                mono: true
                maximumLength: 4
                font.capitalization: Font.AllUppercase
                Accessible.name: qsTr("Sigla do time %1").arg(root.title)
                onTextEdited: typing.restart()
                onEditingFinished: {
                    if (typing.running)
                        root.send("")
                    root.follow()
                }
            }
        }
        TButton {
            Layout.alignment: Qt.AlignBottom
            implicitWidth: 36
            implicitHeight: 36
            fill: root.team.color || Theme.button
            Accessible.name: qsTr("Cor do time %1").arg(root.title)
            onClicked: swatches.visible = !swatches.visible
        }
    }

    ColorSwatches {
        id: swatches
        Layout.fillWidth: true
        visible: false
        controller: root.controller
        colors: root.controller.teamColors
        current: root.team.color || ""
        groupName: qsTr("Cor do time %1").arg(root.title)
        onChosen: picked => root.send(picked)
    }
}
