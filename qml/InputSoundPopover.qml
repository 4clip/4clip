pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Popover "Som de %1" de uma faixa de input (mesma moldura do popover do canal; mudanças valem
// na hora): quando o som sai, para onde vai (só o Master por enquanto), o volume e o atalho para
// as propriedades de áudio.
Popup {
    id: popover

    // A faixa (InputStrip) em edição.
    property var strip: null
    property bool enteredMuted: false
    signal propertiesRequested(int inputId)

    width: 340
    padding: 14
    margins: 8
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    ModalTracker { watched: popover }

    background: Rectangle {
        radius: Theme.radiusControl
        color: Theme.panel
        border.color: Theme.panelBorder
    }

    function openFor(item) {
        parent = item
        x = -width - 8
        y = 0
        strip = item
        enteredMuted = false
        open()
    }

    Connections {
        target: App.inputAudio
        function onEnteredMuted(inputId) {
            if (popover.strip && popover.strip.inputId === inputId)
                popover.enteredMuted = true
        }
    }

    contentItem: ColumnLayout {
        spacing: 14

        AudioChannelPopoverHeader {
            Layout.fillWidth: true
            title: popover.strip ? qsTr("Som de %1").arg(popover.strip.name) : ""
            isNew: false
            onCloseRequested: popover.close()
        }

        InputSoundModeChoice {
            Layout.fillWidth: true
            name: popover.strip ? popover.strip.name : ""
            mode: popover.strip ? popover.strip.audioMode : 0
            onChosen: mode => App.inputAudio.setMode(popover.strip.inputId, mode)
        }

        WarningNote {
            Layout.fillWidth: true
            visible: popover.enteredMuted
            text: qsTr("Entrou mudo para não vazar na transmissão. Tire o mudo quando quiser.")
        }

        // Inputs vão só ao Master: A–E chegam com a etapa 4 (envio de inputs aos buses).
        AudioChannelRoutingChoice {
            Layout.fillWidth: true
            enabled: false
            mixes: 1
        }

        Text {
            Layout.fillWidth: true
            text: qsTr("Volume: %1 dB").arg(popover.strip ? popover.strip.volumeDb.toFixed(1).replace(".", ",") : "")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
        }

        RowLayout {
            Layout.fillWidth: true
            TButton {
                implicitHeight: 36
                textSize: 12
                text: qsTr("Mais opções de áudio…")
                onClicked: {
                    const id = popover.strip.inputId
                    popover.close()
                    popover.propertiesRequested(id)
                }
            }
            Item { Layout.fillWidth: true }
            TButton {
                implicitHeight: 36
                textSize: 12
                text: qsTr("Pronto")
                fill: Theme.primary
                stroke: Theme.primary
                ink: Theme.textOnPrimary
                onClicked: popover.close()
            }
        }
    }
}
