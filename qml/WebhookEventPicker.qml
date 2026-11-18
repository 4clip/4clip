pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// "Eventos" do diálogo Novo webhook: contagem e os grupos do catálogo (App.webhooks.catalog)
// em duas colunas, como no mockup WebhookNew.
ColumnLayout {
    id: picker

    required property WebhookDraftState form
    property string focusedEvent
    signal focusRequested(string name)

    spacing: 12

    RowLayout {
        spacing: 10

        Text {
            text: qsTr("Eventos").toUpperCase()
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11
            font.weight: Font.Bold
            font.letterSpacing: 1.2
        }
        Text {
            text: picker.form.events.length === 1 ? qsTr("1 evento selecionado") : qsTr("%1 eventos selecionados").arg(picker.form.events.length)
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
        }
    }

    GridLayout {
        Layout.fillWidth: true
        columns: 2
        columnSpacing: 10
        rowSpacing: 10

        Repeater {
            model: App.webhooks.catalog

            WebhookEventGroup {
                id: groupCard
                required property var modelData
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                form: picker.form
                groupData: groupCard.modelData
                focusedEvent: picker.focusedEvent
                onFocusRequested: name => picker.focusRequested(name)
            }
        }
    }
}
