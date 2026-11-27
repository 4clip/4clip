pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic

// Lista de inputs do projeto para pôr na programação. Cada clique acrescenta um item no fim;
// o menu fica aberto para montar o roteiro em sequência. Sob o input que oferece itens (o
// Hinário), sub-linhas com os hinos da fila (RundownAddCueRows).
Popup {
    id: menu

    padding: 6
    width: 260
    height: Math.min(360, list.contentHeight + 2 * padding + hint.height)
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    // Nunca sai da janela (com a faixa vazia, o menu abre do "Adicionar" perto da borda).
    margins: 8

    // Ofertas de plugin lidas de novo a cada abertura (a fila do Hinário pode ter mudado).
    property int offersRevision: 0
    onAboutToShow: offersRevision++

    ModalTracker { watched: menu }

    background: Rectangle {
        radius: Theme.radiusControl
        color: Theme.panel
        border.color: Theme.panelBorder
    }

    contentItem: Column {
        spacing: 4

        Text {
            id: hint
            width: parent.width
            leftPadding: 6
            topPadding: 2
            bottomPadding: 4
            text: qsTr("Clique nos inputs na ordem em que vão ao ar")
            color: Theme.textTertiary
            font.family: Theme.sans
            font.pixelSize: 11
            elide: Text.ElideRight
        }

        ListView {
            id: list
            width: parent.width
            height: menu.height - 2 * menu.padding - hint.height - parent.spacing
            clip: true
            model: App.inputs
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {}

            delegate: Column {
                id: row

                required property int inputId
                required property int number
                required property string name

                width: ListView.view.width

                Rectangle {
                    width: row.width
                    height: 32
                    radius: 6
                    color: rowHover.hovered ? Theme.button : "transparent"
                    Accessible.role: Accessible.Button
                    Accessible.name: qsTr("Adicionar %1 à programação").arg(row.name)

                    HoverHandler { id: rowHover; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: App.rundown.addInput(row.inputId) }

                    Row {
                        anchors.verticalCenter: parent.verticalCenter
                        x: 8
                        spacing: 8
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: String(row.number).padStart(2, "0")
                            color: Theme.textSecondary
                            font.family: Theme.mono
                            font.pixelSize: 11
                        }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            width: row.width - 60
                            text: row.name
                            color: Theme.text
                            font.family: Theme.sans
                            font.pixelSize: 12
                            elide: Text.ElideRight
                        }
                    }
                    Text {
                        anchors.right: parent.right
                        anchors.rightMargin: 10
                        anchors.verticalCenter: parent.verticalCenter
                        visible: rowHover.hovered
                        text: "+"
                        color: Theme.accentText
                        font.family: Theme.sans
                        font.pixelSize: 15
                    }
                }

                // Hinos da fila (ou o que o plugin do input oferecer) como itens com pedido.
                RundownAddCueRows {
                    width: row.width
                    inputId: row.inputId
                    revision: menu.offersRevision
                }
            }
        }
    }
}
