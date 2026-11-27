pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Menu ao lado do botão Tela cheia: em que tela o program aparece (o segundo monitor
// automático, um monitor escolhido ou uma janela). Escolher manda para lá e liga; quem decide
// é o ExternalOutputController (showScreenOutputOn).
Popup {
    id: menu

    readonly property OutputLabels labels: OutputLabels {}
    // Só os destinos que uma janela do 4clip desenha (NDI, SDI e câmera virtual ficam nas Saídas).
    readonly property var choices: App.externalOutputs.destinations
        .filter(choice => choice.kind === "auto" || choice.kind === "screen" || choice.kind === "window")

    signal settingsRequested()

    width: 340
    padding: 6
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    ModalTracker { watched: menu }

    background: Rectangle {
        radius: Theme.radiusControl
        color: Theme.panel
        border.color: Theme.panelBorder
    }

    contentItem: ColumnLayout {
        spacing: 2

        Text {
            Layout.leftMargin: 8
            Layout.topMargin: 4
            Layout.bottomMargin: 4
            text: qsTr("Mostrar o program em")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11
            font.weight: Font.Bold
        }
        Repeater {
            model: menu.choices

            TButton {
                required property var modelData
                readonly property bool chosen: App.externalOutputs.screenOutputDestination === modelData.id

                Layout.fillWidth: true
                implicitHeight: 36
                alignLeft: true
                leftPadding: 10
                textSize: 12
                text: (chosen ? "✓  " : "    ") + menu.labels.destination(modelData)
                enabled: modelData.available
                fill: chosen ? Theme.selected : "transparent"
                stroke: "transparent"
                Accessible.name: menu.labels.destination(modelData)
                onClicked: {
                    App.externalOutputs.showScreenOutputOn(modelData.id)
                    menu.close()
                }
            }
        }
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 1
            color: Theme.panelBorder
        }
        TButton {
            Layout.fillWidth: true
            implicitHeight: 36
            alignLeft: true
            leftPadding: 10
            textSize: 12
            text: qsTr("Saídas e multiview…")
            fill: "transparent"
            stroke: "transparent"
            ink: Theme.textSecondary
            onClicked: {
                menu.close()
                menu.settingsRequested()
            }
        }
    }
}
