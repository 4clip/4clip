import QtQuick
import QtQuick.Layouts

// Cabeçalho do popover do canal: título, a explicação da escuta (só no canal novo) e fechar.
RowLayout {
    id: header

    property string title
    property bool isNew: true
    signal closeRequested

    spacing: 8

    ColumnLayout {
        Layout.fillWidth: true
        Layout.alignment: Qt.AlignTop
        spacing: 4

        Text {
            Layout.fillWidth: true
            text: header.title
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 13
            font.weight: Font.DemiBold
            elide: Text.ElideRight
        }
        Text {
            Layout.fillWidth: true
            visible: header.isNew
            text: qsTr("Fale no microfone ou toque algo na mesa de som. O aparelho que está recebendo o som acende.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11.5
            wrapMode: Text.WordWrap
        }
    }
    TButton {
        Layout.alignment: Qt.AlignTop
        implicitWidth: 36
        implicitHeight: 36
        leftPadding: 0
        rightPadding: 0
        fill: "transparent"
        stroke: "transparent"
        Accessible.name: qsTr("Fechar")
        onClicked: header.closeRequested()
        contentItem: Item {
            LineIcon {
                anchors.centerIn: parent
                size: 14
                color: Theme.textSecondary
                path: "M6 6l12 12M18 6L6 18"
            }
        }
    }
}
