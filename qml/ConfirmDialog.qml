import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Confirmação de uma ação que não dá para desfazer no meio do evento (parar a gravação,
// encerrar a transmissão). O foco começa em "cancelar": Enter ou Esc sem querer não param.
Popup {
    id: dialog

    property string title
    property string message
    property string confirmText
    property string cancelText: qsTr("Cancelar")
    signal confirmed

    modal: true
    dim: true
    padding: 20
    width: Math.min(460, (parent ? parent.width : 460) - 48)
    anchors.centerIn: Overlay.overlay
    closePolicy: Popup.CloseOnEscape

    onOpened: keepGoing.forceActiveFocus()

    ModalTracker { watched: dialog }
    Overlay.modal: Rectangle { color: Theme.scrim }

    background: Rectangle {
        radius: Theme.radiusWindow
        color: Theme.panel
        border.color: Theme.panelBorder
    }

    contentItem: ColumnLayout {
        spacing: 14

        Text {
            Layout.fillWidth: true
            text: dialog.title
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 17
            font.weight: Font.DemiBold
            wrapMode: Text.WordWrap
        }
        Text {
            Layout.fillWidth: true
            text: dialog.message
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 13
            wrapMode: Text.WordWrap
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 6
            spacing: 10

            Item { Layout.fillWidth: true }
            TButton {
                id: keepGoing
                implicitHeight: 40
                text: dialog.cancelText
                onClicked: dialog.close()
                Keys.onReturnPressed: dialog.close()
            }
            TButton {
                implicitHeight: 40
                text: dialog.confirmText
                fill: Theme.dangerBg
                stroke: Theme.program
                ink: Theme.dangerText
                onClicked: {
                    dialog.close()
                    dialog.confirmed()
                }
            }
        }
    }
}
