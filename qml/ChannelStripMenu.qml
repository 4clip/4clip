pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Menu do botão direito numa faixa do mixer: editar, renomear (campo Nome já focado) e remover
// (o popover abre já pedindo a confirmação). O Master não tem menu.
Popup {
    id: menu

    signal chosen(string mode) // "edit", "rename" ou "remove"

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
            text: qsTr("Editar canal…")
            onClicked: menu.choose("edit")
        }
        MenuRow {
            text: qsTr("Renomear…")
            onClicked: menu.choose("rename")
        }
        MenuRow {
            text: qsTr("Remover canal…")
            ink: Theme.dangerText
            onClicked: menu.choose("remove")
        }
    }

    function choose(mode) {
        close()
        chosen(mode)
    }

    component MenuRow: TButton {
        Layout.fillWidth: true
        Layout.minimumWidth: 160
        implicitHeight: 32
        alignLeft: true
        leftPadding: 10
        textSize: 12
        fill: "transparent"
        stroke: "transparent"
    }
}
