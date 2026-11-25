import QtQuick

import FourclipUi

// Escolha de uma saída de áudio do computador (monitoramento, bus, fones). A primeira opção é
// "nenhuma" (texto de quem usa); uma saída guardada que sumiu aparece marcada.
TComboBox {
    id: combo

    required property AudioSettingsController audio
    required property string deviceId
    required property string noneLabel

    signal chosen(string id)

    model: {
        const choices = [{ id: "", name: noneLabel }]
        for (const device of audio.outputDevices)
            choices.push({ id: device.id,
                           name: device.missing ? qsTr("%1 (desconectada)").arg(device.name) : device.name })
        return choices
    }
    currentIndex: count > 0 ? indexOfValue(deviceId) : -1
    onActivated: index => chosen(valueAt(index))
}
