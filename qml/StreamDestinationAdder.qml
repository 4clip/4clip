import QtQuick
import QtQuick.Layouts

// Espaço do próximo destino: escolher o serviço cria o destino.
Rectangle {
    id: adder

    property int number: 1

    implicitHeight: content.implicitHeight + 28
    radius: Theme.radiusCard
    color: "transparent"
    border.color: Theme.cardBorder

    ColumnLayout {
        id: content
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        anchors.margins: 14
        spacing: 10

        Text {
            text: qsTr("Destino %1").arg(adder.number).toUpperCase()
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11
            font.weight: Font.Bold
            font.letterSpacing: 1.2
        }
        Text {
            Layout.fillWidth: true
            text: qsTr("Transmita para o YouTube, o Facebook, o site da igreja ou um servidor próprio. Cada destino soma no upload.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
        Flow {
            Layout.fillWidth: true
            spacing: 8
            TButton { text: qsTr("+ YouTube"); onClicked: App.streaming.addDestination("youtube") }
            TButton { text: qsTr("+ Facebook Live"); onClicked: App.streaming.addDestination("facebook") }
            TButton { text: qsTr("+ RTMP personalizado"); onClicked: App.streaming.addDestination("custom") }
        }
    }
}
