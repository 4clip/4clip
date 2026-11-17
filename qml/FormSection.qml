import QtQuick
import QtQuick.Layouts

// Seção de formulário com rótulo em maiúsculas (padrão do mockup).
ColumnLayout {
    id: section

    property string title
    default property alias content: body.data

    spacing: 10

    Text {
        text: section.title.toUpperCase()
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 11
        font.weight: Font.Bold
        font.letterSpacing: 1.2
    }

    ColumnLayout {
        id: body
        Layout.fillWidth: true
        spacing: 12
    }
}
