pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Painel inferior: abas, busca e grade de inputs.
Rectangle {
    id: root

    signal addInputRequested(string group)
    signal propertiesRequested(int inputId)
    signal manageTabsRequested(string groupKey)

    // Rótulo da aba atual, para o cartão de adicionar ("na aba Louvor").
    function currentGroupLabel() {
        const options = App.groups.options
        for (let i = 0; i < options.length; ++i) {
            if (options[i].id === App.currentGroup)
                return options[i].name
        }
        return qsTr("Todos")
    }

    radius: Theme.radiusCard
    color: Theme.panel
    border.color: Theme.panelBorder

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            GroupTabs { onManageRequested: key => root.manageTabsRequested(key) }

            Text {
                Layout.fillWidth: true
                text: qsTr("Clique para mandar ao preview · duplo clique leva ao ar · Cut manda direto ao program")
                color: Theme.textTertiary
                font.family: Theme.sans
                font.pixelSize: 12
                elide: Text.ElideRight
            }

            TextField {
                id: search
                Layout.preferredWidth: 200
                implicitHeight: 30
                placeholderText: qsTr("Buscar input")
                placeholderTextColor: Theme.textTertiary
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 12
                leftPadding: 10
                selectByMouse: true
                text: App.searchText
                onTextEdited: App.searchText = text
                background: Rectangle {
                    radius: 7
                    color: Theme.field
                    border.color: search.activeFocus ? Theme.accentText : Theme.fieldBorder
                }
            }
        }

        Flickable {
            id: scroller
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: width
            contentHeight: grid.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {}

            readonly property int spacing: 8
            readonly property int columns: Math.max(3, Math.floor((width + spacing) / (180 + spacing)))
            readonly property real cardWidth: Math.floor((width - spacing * (columns - 1)) / columns)

            Flow {
                id: grid
                width: scroller.width
                spacing: scroller.spacing

                Repeater {
                    id: cards
                    model: App.visibleInputs
                    delegate: InputCard {
                        width: scroller.cardWidth
                        onPropertiesRequested: id => root.propertiesRequested(id)
                    }
                }

                // Cartão de adicionar input: abre o diálogo já na aba atual.
                Rectangle {
                    id: addCard
                    width: scroller.cardWidth
                    height: 2 + Math.round((scroller.cardWidth - 4) * 9 / 16) + Theme.inputCardFooter
                    radius: Theme.radiusCard
                    color: "transparent"
                    border.color: addHover.hovered ? Theme.accent : Theme.fieldBorder

                    HoverHandler { id: addHover; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: root.addInputRequested(App.currentGroup) }
                    Accessible.role: Accessible.Button
                    Accessible.name: qsTr("Adicionar input")

                    Column {
                        anchors.centerIn: parent
                        spacing: 4
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: "+"
                            color: Theme.textSecondary
                            font.family: Theme.sans
                            font.pixelSize: 22
                        }
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: qsTr("Adicionar input")
                            color: Theme.textButton
                            font.family: Theme.sans
                            font.pixelSize: 12
                            font.weight: Font.DemiBold
                        }
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: qsTr("na aba %1").arg(root.currentGroupLabel())
                            color: Theme.textTertiary
                            font.family: Theme.sans
                            font.pixelSize: 11
                        }
                    }
                }
            }

            Text {
                visible: cards.count === 0 && App.searchText.length > 0
                anchors.top: grid.bottom
                anchors.topMargin: 12
                text: qsTr("Nenhum input encontrado para “%1”.").arg(App.searchText)
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
            }
        }
    }
}
