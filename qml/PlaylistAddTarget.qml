pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Fim da faixa da Playlist: soltar inputs da grade (ou um item da própria lista) aqui põe no
// fim; o clique abre a lista de inputs, que fica aberta para adicionar vários seguidos.
Rectangle {
    id: target

    signal dropped(list<string> keys)

    implicitWidth: 150
    implicitHeight: 134
    radius: Theme.radiusCard
    color: area.containsDrag ? Theme.selected : "transparent"
    border.width: 1.5
    border.color: area.containsDrag || mouse.hovered ? Theme.accent : Theme.fieldBorder

    DropArea {
        id: area
        anchors.fill: parent
        keys: ["fourclip/inputs", "fourclip/playlist-row"]
        onDropped: drop => target.dropped(drop.keys)
    }
    HoverHandler { id: mouse }

    TButton {
        anchors.fill: parent
        anchors.margins: 2
        fill: "transparent"
        stroke: "transparent"
        ink: area.containsDrag ? Theme.accentText : Theme.textSecondary
        textSize: 12
        text: area.containsDrag ? qsTr("Soltar aqui") : qsTr("+ Adicionar")
        subtitle: area.containsDrag ? "" : qsTr("ou arraste da grade")
        enabled: App.playlist.canAdd
        Accessible.name: qsTr("Adicionar inputs à Playlist")
        onClicked: picker.open()
    }

    Popup {
        id: picker
        y: -height - 6
        width: 280
        height: Math.min(360, list.contentHeight + 60)
        padding: 8
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

        ModalTracker { watched: picker }

        background: Rectangle {
            radius: Theme.radiusCard
            color: Theme.panel
            border.color: Theme.panelBorder
        }

        contentItem: ColumnLayout {
            spacing: 6

            ListView {
                id: list
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                spacing: 2
                model: App.inputs
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}

                delegate: TButton {
                    required property int inputId
                    required property int number
                    required property string name

                    width: ListView.view.width
                    implicitHeight: 32
                    alignLeft: true
                    leftPadding: 10
                    textSize: 12
                    text: qsTr("%1 · %2").arg(number).arg(name)
                    fill: "transparent"
                    stroke: "transparent"
                    enabled: App.playlist.canAdd
                    Accessible.name: qsTr("Adicionar %1 à Playlist").arg(name)
                    onClicked: App.playlist.addInput(inputId)
                }
            }
            TButton {
                Layout.alignment: Qt.AlignRight
                implicitHeight: 32
                text: qsTr("Pronto")
                onClicked: picker.close()
            }
        }
    }
}
