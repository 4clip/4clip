import QtQuick
import QtQuick.Layouts

// Cabeçalho das boas-vindas: marca, "Primeiros passos", contador de slides e "Pular apresentação".
Item {
    id: header

    property string counter
    signal skipRequested

    implicitHeight: 56

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 20
        anchors.rightMargin: 16
        spacing: 12

        BrandMark { markHeight: 17 }
        Text {
            text: "4clip"
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 18
            font.weight: Font.Bold
        }
        Text {
            text: qsTr("Primeiros passos")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
        }
        Item { Layout.fillWidth: true }
        Text {
            text: header.counter
            color: Theme.textSecondary
            font.family: Theme.mono
            font.pixelSize: 12
        }
        TButton {
            implicitHeight: 36
            text: qsTr("Pular apresentação")
            fill: "transparent"
            stroke: "transparent"
            ink: Theme.textButton
            font.weight: Font.Normal
            onClicked: header.skipRequested()
        }
    }
}
