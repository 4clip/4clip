import QtQuick
import QtQuick.Layouts
import FourclipUi

// Cabeçalho da janela Placar: título, esporte e times, "No ar agora" (vermelho quando algum input
// Placar está no program ou num overlay; o preview não conta) e o botão de fechar. Nomes longos
// são cortados no fim, para o selo e o ✕ caberem na largura mínima.
Rectangle {
    id: root

    required property var controller
    property string subtitle: ""
    signal closeRequested

    implicitHeight: 56
    color: Theme.panel

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 20
        anchors.rightMargin: 12
        spacing: 12

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            Text {
                Layout.fillWidth: true
                elide: Text.ElideRight
                text: qsTr("Placar")
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 16
                font.weight: Font.DemiBold
            }
            Text {
                Layout.fillWidth: true
                visible: root.subtitle.length > 0
                elide: Text.ElideRight
                text: root.subtitle
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
            }
        }
        Rectangle {
            Layout.maximumWidth: root.width / 3
            implicitWidth: onAirLabel.implicitWidth + 16
            implicitHeight: 24
            radius: 5
            color: root.controller.onAir ? Theme.program : Theme.button
            Accessible.role: Accessible.StaticText
            Accessible.name: root.controller.onAirText

            Text {
                id: onAirLabel
                anchors.centerIn: parent
                width: Math.min(implicitWidth, parent.width - 16)
                elide: Text.ElideRight
                text: root.controller.onAirText.toUpperCase()
                color: root.controller.onAir ? Theme.programLabel : Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 11
                font.weight: Font.Bold
                font.letterSpacing: 0.8
            }
        }
        TButton {
            implicitWidth: 36
            implicitHeight: 36
            leftPadding: 0
            rightPadding: 0
            text: "✕"
            Accessible.name: qsTr("Fechar janela Placar")
            onClicked: root.closeRequested()
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 1
        color: Theme.panelBorder
    }
}
