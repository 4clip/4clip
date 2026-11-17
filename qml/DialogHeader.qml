import QtQuick
import QtQuick.Layouts

// Título de diálogo: título, subtítulo e botão de fechar (cascas A, B e C do STYLE.md).
RowLayout {
    id: header

    property string title
    property string subtitle
    signal closeRequested

    Layout.preferredHeight: 60
    Layout.leftMargin: 20
    Layout.rightMargin: 12
    spacing: 12

    Column {
        Layout.fillWidth: true
        Text {
            text: header.title
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 17
            font.weight: Font.DemiBold
        }
        Text {
            visible: header.subtitle.length > 0
            text: header.subtitle
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
        }
    }

    TButton {
        implicitWidth: 36
        implicitHeight: 36
        leftPadding: 0
        rightPadding: 0
        text: "×"
        textSize: 18
        Accessible.name: qsTr("Fechar")
        onClicked: header.closeRequested()
    }
}
