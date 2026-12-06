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

    // "grid" (cartões) ou "rundown" (Programação).
    property string view: "grid"
    // Menor altura com a barra de cima e uma fileira de cartões compactos inteira.
    readonly property real minimumHeight: 2 * layout.anchors.margins + header.implicitHeight + layout.spacing
                                          + 2 + Theme.inputCardMinThumb + Theme.inputCardFooterCompact

    radius: Theme.radiusCard
    color: Theme.panel
    border.color: Theme.panelBorder

    ColumnLayout {
        id: layout
        anchors.fill: parent
        anchors.margins: 10
        spacing: 10

        RowLayout {
            id: header
            Layout.fillWidth: true
            spacing: 12

            TChoiceButton {
                implicitHeight: 30
                textSize: 12
                text: qsTr("Inputs")
                chosen: root.view === "grid"
                onClicked: root.view = "grid"
            }
            TChoiceButton {
                implicitHeight: 30
                textSize: 12
                text: qsTr("Programação")
                chosen: root.view === "rundown"
                onClicked: root.view = "rundown"
            }

            Rectangle { Layout.preferredWidth: 1; Layout.preferredHeight: 22; color: Theme.panelBorder }

            GroupTabs {
                visible: root.view === "grid"
                onManageRequested: key => root.manageTabsRequested(key)
            }

            Item {
                Layout.fillWidth: true
                visible: root.view !== "grid"
            }

            Text {
                Layout.fillWidth: true
                visible: root.view === "grid"
                text: qsTr("Clique para mandar ao preview · duplo clique leva ao ar · Cut manda direto ao program")
                color: Theme.textTertiary
                font.family: Theme.sans
                font.pixelSize: 12
                elide: Text.ElideRight
            }

            TextField {
                id: search
                visible: root.view === "grid"
                Layout.preferredWidth: 200
                implicitHeight: 30
                placeholderText: qsTr("Buscar input")
                // Esc ou Enter saem da busca: as teclas voltam a ser atalhos do switcher.
                Keys.onEscapePressed: focus = false
                onAccepted: focus = false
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

        // Inputs: a grade de cartões. Programação: o roteiro do evento.
        Loader {
            id: body
            Layout.fillWidth: true
            Layout.fillHeight: true
            sourceComponent: root.view === "rundown" ? rundownView : gridView
        }
    }

    // Tour do primeiro evento: os passos da câmera e do título acontecem na grade (o alvo
    // "inputGrid" fica no InputGrid; aqui só se volta à grade quando o tour começa).
    Connections {
        target: App.tour
        function onActiveChanged() {
            if (App.tour.active)
                root.view = "grid"
        }
    }

    Component {
        id: gridView
        InputGrid {
            onAddInputRequested: group => root.addInputRequested(group)
            onPropertiesRequested: id => root.propertiesRequested(id)
        }
    }

    Component {
        id: rundownView
        RundownPanel {}
    }
}
