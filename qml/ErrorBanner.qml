import QtQuick
import QtQuick.Layouts

// Aviso de falha informada pelo motor (câmera, gravação, libobs). Some ao fechar.
Rectangle {
    id: root

    visible: App.lastError.length > 0
    implicitHeight: visible ? row.implicitHeight + 16 : 0
    radius: Theme.radiusControl
    color: Theme.dangerBg
    border.color: Theme.dangerBorder

    RowLayout {
        id: row
        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: 8
        spacing: 12

        Text {
            Layout.fillWidth: true
            text: App.lastError
            color: Theme.dangerText
            font.family: Theme.sans
            font.pixelSize: 13
            wrapMode: Text.WordWrap
        }

        TButton {
            implicitHeight: 30
            textSize: 12
            text: qsTr("Fechar")
            fill: "transparent"
            stroke: Theme.dangerBorder
            ink: Theme.dangerText
            Accessible.name: qsTr("Fechar aviso")
            onClicked: App.dismissError()
        }
    }
}
