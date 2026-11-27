pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Menu de um item da faixa da Playlist: tempos prontos (sem digitar), Auto para vídeo, outro
// tempo, usar este tempo em todos, tocar a partir daqui e tirar da lista.
Popup {
    id: menu

    property int row: -1
    property bool video: false
    property bool autoTime: false
    property int durationMs: 0

    readonly property var presets: [5, 10, 15, 30, 60]

    padding: 6
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    ModalTracker { watched: menu }

    background: Rectangle {
        radius: Theme.radiusControl
        color: Theme.panel
        border.color: Theme.panelBorder
    }

    contentItem: ColumnLayout {
        spacing: 2

        Repeater {
            model: menu.presets

            MenuRow {
                required property int modelData
                text: modelData < 60 ? qsTr("%1 s").arg(modelData) : qsTr("%1 min").arg(modelData / 60)
                marked: !menu.autoTime && menu.durationMs === modelData * 1000
                onClicked: {
                    App.playlist.setDurationMs(menu.row, modelData * 1000)
                    menu.close()
                }
            }
        }
        MenuRow {
            visible: menu.video
            text: qsTr("Auto (até o vídeo acabar)")
            marked: menu.autoTime
            onClicked: {
                App.playlist.setAuto(menu.row, true)
                menu.close()
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            TTextField {
                id: otherField
                Layout.fillWidth: true
                implicitHeight: 30
                mono: true
                placeholderText: qsTr("Outro: 45 ou 1:30")
                Accessible.name: qsTr("Outro tempo para o item")
                onAccepted: {
                    if (App.playlist.setDuration(menu.row, text)) {
                        text = ""
                        menu.close()
                    } else {
                        invalid.visible = true
                    }
                }
                onTextChanged: invalid.visible = false
            }
        }
        Text {
            id: invalid
            visible: false
            text: qsTr("Use 45 ou 1:30")
            color: Theme.warningText
            font.family: Theme.sans
            font.pixelSize: 11
        }
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 1
            color: Theme.panelBorder
        }
        MenuRow {
            text: qsTr("Usar este tempo em todos")
            onClicked: {
                App.playlist.applyDurationToAll(menu.row)
                menu.close()
            }
        }
        MenuRow {
            text: qsTr("Tocar a partir daqui")
            onClicked: {
                App.playlist.startAt(menu.row)
                menu.close()
            }
        }
        MenuRow {
            text: qsTr("Tirar da Playlist")
            ink: Theme.dangerText
            onClicked: {
                App.playlist.remove(menu.row)
                menu.close()
            }
        }
    }

    component MenuRow: TButton {
        property bool marked: false

        Layout.fillWidth: true
        implicitHeight: 32
        alignLeft: true
        leftPadding: 10
        textSize: 12
        fill: marked ? Theme.selected : "transparent"
        stroke: "transparent"
    }
}
