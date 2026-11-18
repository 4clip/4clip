import QtQuick
import QtQuick.Layouts

// Seção em cartão das páginas de Configurações (mockup SettingsAudio): rótulo em maiúsculas,
// descrição opcional e o conteúdo abaixo.
Rectangle {
    id: card

    property string title
    property string description: ""
    default property alias content: body.data

    implicitHeight: column.implicitHeight + 32
    radius: Theme.radiusCard
    color: Theme.card
    border.color: Theme.cardBorder

    ColumnLayout {
        id: column
        x: 16
        y: 16
        width: parent.width - 32
        spacing: 12

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 3

            Text {
                text: card.title.toUpperCase()
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 11
                font.weight: Font.Bold
                font.letterSpacing: 1.2
            }
            Text {
                Layout.fillWidth: true
                visible: card.description.length > 0
                text: card.description
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
        }

        ColumnLayout {
            id: body
            Layout.fillWidth: true
            spacing: 14
        }
    }
}
