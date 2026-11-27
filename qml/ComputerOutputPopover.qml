import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Popover do "Aqui" do Master: os controles do "Som neste computador" (os mesmos do cartão em
// Configurações › Áudio).
Popup {
    id: popover

    width: 300
    padding: 14
    margins: 8
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    ModalTracker { watched: popover }

    background: Rectangle {
        radius: Theme.radiusControl
        color: Theme.panel
        border.color: Theme.panelBorder
    }

    contentItem: ComputerOutputFields {}
}
