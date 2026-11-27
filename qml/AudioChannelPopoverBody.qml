import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Corpo rolável do popover do canal: de onde vem o som, quais entradas, avisos, nome e para onde
// vai. Lê e escreve no popover (rascunho do canal novo) ou no App (canal em edição).
ScrollView {
    id: body

    // O AudioChannelPopover dono deste corpo.
    required property var owner
    readonly property alias nameField: nameField

    contentWidth: availableWidth
    clip: true

    ColumnLayout {
        width: body.availableWidth
        spacing: 14

        AudioInputPicker {
            Layout.fillWidth: true
            selectedDevice: body.owner.device
            exceptRow: body.owner.row
            pendingDevice: body.owner.pendingDevice
            onPicked: deviceId => body.owner.pick(deviceId)
            onSwapCancelled: body.owner.pendingDevice = ""
            onSwapConfirmed: {
                App.audioChannels.setDevice(body.owner.row, body.owner.pendingDevice)
                body.owner.pendingDevice = ""
            }
        }

        AudioInputsChoice {
            Layout.fillWidth: true
            inputs: body.owner.isNew ? body.owner.draftInputs : body.owner.strip.deviceInputs
        }

        AudioChannelWarnings {
            Layout.fillWidth: true
            device: body.owner.device
            mixes: body.owner.mixes
            exceptRow: body.owner.row
        }

        AudioChannelNameField {
            id: nameField
            Layout.fillWidth: true
            text: body.owner.isNew ? body.owner.draftName : body.owner.strip.name
            exceptRow: body.owner.row
            onEdited: text => {
                if (body.owner.isNew) {
                    body.owner.draftName = text
                    body.owner.nameEdited = true
                }
            }
            onCommitted: text => {
                if (!body.owner.isNew)
                    App.audioChannels.rename(body.owner.row, text)
            }
        }

        AudioChannelRoutingChoice {
            Layout.fillWidth: true
            mixes: body.owner.mixes
            onToggled: (letter, mix) => {
                if (body.owner.isNew)
                    body.owner.draftMixes ^= 1 << mix
                else
                    App.audioRouting.toggle(body.owner.row, letter)
            }
        }
    }
}
