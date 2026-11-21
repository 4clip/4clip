import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Conta-gotas do chroma key: um quadro parado do input, sem os filtros da aba Imagem; um
// clique escolhe a cor da chave (média em volta do ponto, no ColorPickerController) e fecha.
// Quem aplica a cor é a ImageTab, pelo sinal App.colorPicker.picked.
Popup {
    id: picker

    property int inputId: -1

    function openFor(id) {
        inputId = id
        App.colorPicker.open(id)
        open()
    }

    anchors.centerIn: Overlay.overlay
    width: 520
    padding: 14
    margins: 8
    modal: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    onClosed: App.colorPicker.close()

    ModalTracker { watched: picker }

    background: Rectangle {
        radius: Theme.radiusCard
        color: Theme.panel
        border.color: Theme.panelBorder
    }

    contentItem: ColumnLayout {
        spacing: 10

        Text {
            Layout.fillWidth: true
            text: qsTr("Clique na cor do fundo")
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 14
            font.weight: Font.DemiBold
        }
        Text {
            Layout.fillWidth: true
            text: qsTr("O quadro aparece sem a correção de cor e sem o chroma, como chega da fonte.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: Math.round(width * 9 / 16)
            radius: Theme.radiusControl
            color: "black"
            border.color: Theme.fieldBorder

            FrameView {
                id: frame
                anchors.fill: parent
                anchors.margins: 1
                picker: App.colorPicker
                Accessible.role: Accessible.Graphic
                Accessible.name: qsTr("Quadro do input para escolher a cor da chave")

                HoverHandler { cursorShape: Qt.CrossCursor; enabled: App.colorPicker.hasFrame }
                TapHandler {
                    enabled: App.colorPicker.hasFrame
                    onTapped: eventPoint => {
                        const point = frame.framePointAt(eventPoint.position.x, eventPoint.position.y)
                        if (point.x < 0)
                            return
                        App.colorPicker.pick(point.x, point.y)
                        picker.close()
                    }
                }
            }
            Text {
                anchors.centerIn: parent
                visible: !App.colorPicker.hasFrame
                text: App.colorPicker.failed ? qsTr("Não deu para ler o quadro deste input.")
                                             : qsTr("Lendo o quadro…")
                color: App.colorPicker.failed ? Theme.warning : Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Item { Layout.fillWidth: true }
            TButton {
                implicitHeight: 36
                text: qsTr("Ler de novo")
                enabled: !App.colorPicker.waiting
                Accessible.name: qsTr("Ler o quadro do input de novo")
                onClicked: App.colorPicker.open(picker.inputId)
            }
            TButton {
                implicitHeight: 36
                text: qsTr("Cancelar")
                onClicked: picker.close()
            }
        }
    }
}
