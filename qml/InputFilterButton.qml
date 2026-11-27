pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// "Todos ▾" do grupo INPUTS do mixer: quais faixas de input aparecem (lembrado neste computador).
// Desenho de 20 px; o alvo clicável tem 36 px.
TButton {
    id: button

    readonly property var labels: [qsTr("Todos com som"), qsTr("Só os que estão no ar ou em preview"), qsTr("Nenhum")]

    implicitHeight: 36
    topInset: 8
    bottomInset: 8
    leftPadding: 6
    rightPadding: 6
    textSize: 10
    text: (App.inputAudio.stripFilter === 0 ? qsTr("Todos") : App.inputAudio.stripFilter === 1 ? qsTr("No ar") : qsTr("Nenhum")) + " ▾"
    Accessible.name: qsTr("Quais faixas de input mostrar: %1").arg(labels[App.inputAudio.stripFilter])
    onClicked: menu.open()

    Popup {
        id: menu
        y: button.height
        padding: 6
        margins: 8
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

        ModalTracker { watched: menu }

        background: Rectangle {
            radius: Theme.radiusControl
            color: Theme.panel
            border.color: Theme.panelBorder
        }
        contentItem: ColumnLayout {
            spacing: 2
            Repeater {
                model: button.labels
                TButton {
                    required property string modelData
                    required property int index
                    Layout.fillWidth: true
                    Layout.minimumWidth: 230
                    implicitHeight: 32
                    alignLeft: true
                    leftPadding: 10
                    textSize: 12
                    text: modelData
                    fill: App.inputAudio.stripFilter === index ? Theme.selected : "transparent"
                    stroke: "transparent"
                    onClicked: {
                        App.inputAudio.stripFilter = index
                        menu.close()
                    }
                }
            }
        }
    }
}
