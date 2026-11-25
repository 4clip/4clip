pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// A "cola" dos atalhos: abre com ? na tela principal e mostra os atalhos que valem agora
// (os do preset primeiro). Editar leva para Configurações › Atalhos e controladores.
Popup {
    id: sheet

    signal editRequested

    modal: true
    dim: true
    padding: 0
    width: Math.min(760, (parent ? parent.width : 760) - 48)
    height: Math.min(640, (parent ? parent.height : 640) - 48)
    anchors.centerIn: Overlay.overlay
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    onOpened: closeButton.forceActiveFocus()

    ModalTracker { watched: sheet }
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
            title: qsTr("Atalhos de teclado")
            subtitle: qsTr("Valem com a janela do 4clip em primeiro plano, fora de campos de texto.")
            onCloseRequested: sheet.close()
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.panelBorder }

        GridView {
            id: grid
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: 16
            clip: true
            cellWidth: width / 2
            cellHeight: 44
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {}
            model: App.shortcuts.shortcuts

            delegate: RowLayout {
                id: entry
                required property var modelData
                width: grid.cellWidth - 12
                height: grid.cellHeight
                spacing: 10

                Rectangle {
                    Layout.preferredWidth: Math.max(36, keys.implicitWidth + 14)
                    Layout.preferredHeight: 26
                    radius: 6
                    color: Theme.field
                    border.color: Theme.fieldBorder
                    Text {
                        id: keys
                        anchors.centerIn: parent
                        text: entry.modelData.keysText
                        color: Theme.text
                        font.family: Theme.mono
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                    }
                }
                Column {
                    Layout.fillWidth: true
                    Text {
                        width: parent.width
                        text: entry.modelData.actionLabel
                        color: Theme.text
                        font.family: Theme.sans
                        font.pixelSize: 13
                        elide: Text.ElideRight
                    }
                    Text {
                        width: parent.width
                        text: entry.modelData.targetText
                        color: Theme.textTertiary
                        font.family: Theme.sans
                        font.pixelSize: 11
                        elide: Text.ElideRight
                    }
                }
            }
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.panelBorder }

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 60
            Layout.leftMargin: 20
            Layout.rightMargin: 16
            spacing: 8

            Item { Layout.fillWidth: true }
            TButton {
                text: qsTr("Editar atalhos")
                onClicked: {
                    sheet.close()
                    sheet.editRequested()
                }
            }
            TButton {
                id: closeButton
                text: qsTr("Fechar")
                fill: Theme.primary
                stroke: Theme.primary
                onClicked: sheet.close()
            }
        }
    }
}
