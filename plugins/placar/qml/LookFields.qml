pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import FourclipUi

// Visual de um input Placar: barra no topo (com a posição) ou tela cheia. Cada input escolhe o
// seu; todos mostram o mesmo jogo. `layout` ("bar"/"full") e `corner` ("topLeft"…); a escolha
// sai em `edited(layout, corner)`.
FormSection {
    id: root

    property string layout: "bar"
    property string corner: "topLeft"
    signal edited(string layout, string corner)

    title: qsTr("Visual deste input")

    RowLayout {
        Layout.fillWidth: true
        spacing: 6

        TChoiceButton {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            implicitHeight: 52
            text: qsTr("Barra no topo")
            subtitle: qsTr("Fica por cima da câmera, num overlay")
            chosen: root.layout === "bar"
            onClicked: root.edited("bar", root.corner)
        }
        TChoiceButton {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            implicitHeight: 52
            text: qsTr("Tela cheia")
            subtitle: qsTr("Para o intervalo e o fim de jogo")
            chosen: root.layout === "full"
            onClicked: root.edited("full", root.corner)
        }
    }

    FormField {
        Layout.fillWidth: true
        visible: root.layout === "bar"
        label: qsTr("Posição")

        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            Repeater {
                model: [
                    { key: "topLeft", name: qsTr("Esquerda") },
                    { key: "topCenter", name: qsTr("Centro") },
                    { key: "topRight", name: qsTr("Direita") }
                ]

                TChoiceButton {
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: modelData.name
                    chosen: root.corner === modelData.key
                    onClicked: root.edited(root.layout, modelData.key)
                }
            }
        }
    }
}
