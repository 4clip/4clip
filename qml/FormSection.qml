import QtQuick
import QtQuick.Layouts

// Seção de formulário com rótulo em maiúsculas (padrão do mockup).
ColumnLayout {
    id: section

    property string title
    property string info: ""
    default property alias content: body.data

    spacing: 10

    RowLayout {
        spacing: 6

        Text {
            text: section.title.toUpperCase()
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11
            font.weight: Font.Bold
            font.letterSpacing: 1.2
        }

        InfoTip {
            visible: section.info.length > 0
            text: section.info
        }
    }

    ColumnLayout {
        id: body
        Layout.fillWidth: true
        spacing: 12
    }
}
