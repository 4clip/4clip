import QtQuick
import QtQuick.Layouts

// Seção de formulário com rótulo em maiúsculas (padrão do mockup).
ColumnLayout {
    id: section

    property string title
    property string info: ""
    // O controle principal da fonte (a câmera, o texto do título): o tour aponta para ele.
    property Item sourceField: null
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
