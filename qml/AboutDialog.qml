import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// "Sobre o Take": marca, versão e motor em uso. Abre pelo nome do app na barra superior.
Popup {
    id: dialog

    modal: true
    dim: true
    padding: 28
    width: Math.min(380, (parent ? parent.width : 380) - 48)
    anchors.centerIn: Overlay.overlay
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    onOpened: closeButton.forceActiveFocus()

    ModalTracker { watched: dialog }
    Overlay.modal: Rectangle { color: "#99000000" }

    background: Rectangle {
        radius: Theme.radiusWindow
        color: Theme.panel
        border.color: Theme.panelBorder
    }

    component Line: Text {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignHCenter
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 13
        wrapMode: Text.WordWrap
    }

    contentItem: ColumnLayout {
        spacing: 6

        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 84
            Layout.preferredHeight: 84
            Layout.bottomMargin: 10
            radius: Theme.radiusWindow * 1.5
            color: Theme.window
            border.color: Theme.cardBorder

            BrandMark {
                anchors.centerIn: parent
                markHeight: 44
            }
        }

        Text {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: "Take"
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 24
            font.weight: Font.Bold
        }
        Line {
            text: qsTr("Versão %1").arg(Qt.application.version)
            font.family: Theme.mono
            font.pixelSize: 12
        }
        Line {
            Layout.topMargin: 8
            text: qsTr("Switcher de vídeo ao vivo para igrejas.")
            color: Theme.text
        }
        Line {
            text: qsTr("Motor de vídeo: %1").arg(App.engineName)
        }

        TButton {
            id: closeButton
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 16
            implicitHeight: 40
            text: qsTr("Fechar")
            onClicked: dialog.close()
            Keys.onReturnPressed: dialog.close()
        }
    }
}
