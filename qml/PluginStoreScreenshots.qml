pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Capturas de tela de um plugin da loja, numa faixa que rola na horizontal. O fundo é o do
// vídeo: são imagens da saída do plugin.
ListView {
    id: strip

    property var shots: []

    visible: shots.length > 0
    implicitHeight: visible ? 180 : 0
    orientation: ListView.Horizontal
    spacing: 10
    clip: true
    model: shots

    delegate: ColumnLayout {
        id: shot

        required property var modelData

        width: 256
        height: strip.height
        spacing: 4

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: width * 9 / 16
            radius: Theme.radiusControl
            color: Theme.video
            clip: true

            Image {
                anchors.fill: parent
                source: shot.modelData.url
                sourceSize: Qt.size(width, height)
                fillMode: Image.PreserveAspectFit
                asynchronous: true
            }
        }
        Text {
            Layout.fillWidth: true
            text: shot.modelData.caption ?? ""
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11
            elide: Text.ElideRight
        }
    }
}
