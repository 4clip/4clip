pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Botão direito numa faixa de input: quando o som sai (marca de escolha única), ouvir só nos
// fones (o Solo) e as propriedades de áudio do input.
Popup {
    id: menu

    property int inputId: -1
    property int audioMode: 0
    signal propertiesRequested

    readonly property bool soloOn: App.headphonesSolo.input === inputId

    padding: 6
    margins: 8
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    ModalTracker { watched: menu }

    background: Rectangle {
        radius: Theme.radiusControl
        color: Theme.panel
        border.color: Theme.panelBorder
    }

    contentItem: ColumnLayout {
        spacing: 2

        MenuRow {
            text: qsTr("Segue o vídeo")
            marked: menu.audioMode === 0
            onClicked: menu.run(() => App.inputAudio.setMode(menu.inputId, 0))
        }
        MenuRow {
            text: qsTr("Sempre ligado")
            marked: menu.audioMode === 1
            enabled: App.inputAudio.alwaysOnAvailable
            onClicked: menu.run(() => App.inputAudio.setMode(menu.inputId, 1))
        }
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 1
            color: Theme.panelBorder
        }
        MenuRow {
            text: qsTr("Ouvir só nos fones")
            marked: menu.soloOn
            enabled: App.headphonesSolo.available
            onClicked: menu.run(() => App.headphonesSolo.setSolo(menu.inputId, !menu.soloOn))
        }
        MenuRow {
            text: qsTr("Propriedades de áudio…")
            onClicked: menu.run(() => menu.propertiesRequested())
        }
    }

    function run(action) {
        close()
        action()
    }

    component MenuRow: TButton {
        property bool marked: false

        Layout.fillWidth: true
        Layout.minimumWidth: 190
        implicitHeight: 32
        alignLeft: true
        leftPadding: 10
        textSize: 12
        fill: marked ? Theme.selected : "transparent"
        stroke: "transparent"
        Accessible.checkable: true
        Accessible.checked: marked
    }
}
