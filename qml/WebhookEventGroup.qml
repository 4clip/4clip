pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Grupo de eventos do diálogo Novo webhook (mockup WebhookNew): cabeçalho com contagem e
// Todos/Nenhum, e uma linha por evento com a caixa de marcar e o nome que mostra o exemplo.
// Eventos indisponíveis (ex.: hino, que chega com o plugin) aparecem apagados, com o motivo.
Rectangle {
    id: group

    required property WebhookDraftState form
    required property var groupData // {key, name, events: [{name, label, when, available, reason}]}
    property string focusedEvent
    signal focusRequested(string name)

    readonly property var choosable: groupData.events.filter(event => event.available).map(event => event.name)
    readonly property int chosenCount: groupData.events.filter(event => form.hasEvent(event.name)).length
    readonly property bool allChosen: choosable.length > 0 && choosable.every(name => form.hasEvent(name))

    implicitHeight: column.implicitHeight + 2
    radius: Theme.radiusCard
    color: Theme.card
    border.color: Theme.cardBorder
    clip: true

    ColumnLayout {
        id: column
        x: 1
        y: 1
        width: parent.width - 2
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 42
            Layout.leftMargin: 12
            Layout.rightMargin: 10
            spacing: 8

            Text {
                Layout.fillWidth: true
                text: group.groupData.name
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }
            Text {
                text: qsTr("%1 de %2").arg(group.chosenCount).arg(group.groupData.events.length)
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
            }
            TButton {
                implicitHeight: 26
                leftPadding: 8
                rightPadding: 8
                textSize: 12
                ink: Theme.textButton
                enabled: group.choosable.length > 0
                text: group.allChosen ? qsTr("Nenhum") : qsTr("Todos")
                Accessible.name: group.allChosen ? qsTr("Desmarcar os eventos de %1").arg(group.groupData.name)
                                                 : qsTr("Marcar os eventos de %1").arg(group.groupData.name)
                onClicked: group.form.setEvents(group.choosable, !group.allChosen)
            }
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.cardBorder }

        Repeater {
            model: group.groupData.events

            WebhookEventRow {
                id: row
                required property var modelData
                Layout.fillWidth: true
                event: row.modelData
                checked: group.form.hasEvent(row.modelData.name)
                focused: group.focusedEvent === row.modelData.name
                onToggled: on => {
                    group.form.setEvent(row.modelData.name, on)
                    group.focusRequested(row.modelData.name)
                }
                onFocusRequested: group.focusRequested(row.modelData.name)
            }
        }
    }
}
