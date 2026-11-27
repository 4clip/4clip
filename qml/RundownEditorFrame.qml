import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Casca das janelas de edição da Programação (item e bloco): título, conteúdo e rodapé com
// "Pronto" à direita. Fica aberta enquanto o operador mexe; cada campo grava sozinho.
Popup {
    id: frame

    property string title
    property string subtitle
    default property alias content: body.data
    // Botões do rodapé à esquerda (ações secundárias, como tirar da programação).
    property alias footerLeft: footerLeft.data

    modal: true
    dim: true
    padding: 0
    width: Math.min(420, (parent ? parent.width : 420) - 48)
    anchors.centerIn: Overlay.overlay
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    ModalTracker { watched: frame }
    Overlay.modal: Rectangle { color: Theme.scrim }

    background: Rectangle {
        radius: Theme.radiusWindow
        color: Theme.panel
        border.color: Theme.panelBorder
    }

    contentItem: ColumnLayout {
        spacing: 0

        DialogHeader {
            Layout.fillWidth: true
            title: frame.title
            subtitle: frame.subtitle
            onCloseRequested: frame.close()
        }

        ColumnLayout {
            id: body
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 20
            Layout.bottomMargin: 8
            spacing: 14
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 20
            spacing: 10

            RowLayout {
                id: footerLeft
                spacing: 10
            }
            Item { Layout.fillWidth: true }
            TButton {
                implicitHeight: 40
                text: qsTr("Pronto")
                fill: Theme.primary
                stroke: Theme.primary
                ink: Theme.textOnPrimary
                onClicked: frame.close()
            }
        }
    }
}
