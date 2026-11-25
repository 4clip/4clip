import QtQuick

import FourclipUi

// Escolha da mixagem de uma saída (fones, destino de transmissão, gravação): o Master e os buses
// ativos de Configurações › Áudio. Um bus escolhido que foi desligado continua na caixa, marcado
// "(desligado)", para o operador ver a escolha real; o aviso do campo diz que vai o Master
// (AudioSettings::effectiveMix). Os outros buses desligados não aparecem.
TComboBox {
    id: combo

    required property int mix
    signal chosen(int choice)

    readonly property var buses: App.audioSettings.buses

    function busName(bus) {
        return bus.name.length > 0 ? qsTr("Bus %1 · %2").arg(bus.letter).arg(bus.name) : qsTr("Bus %1").arg(bus.letter)
    }

    function choices() {
        const list = [{ id: 0, name: qsTr("Master") }]
        for (const bus of combo.buses) {
            if (bus.active)
                list.push({ id: bus.mix, name: combo.busName(bus) })
            else if (bus.mix === combo.mix)
                list.push({ id: bus.mix, name: qsTr("%1 (desligado)").arg(combo.busName(bus)) })
        }
        return list
    }

    model: choices()
    // Ler `count` refaz a conta quando a lista chega.
    currentIndex: count > 0 ? Math.max(0, indexOfValue(mix)) : -1
    onActivated: index => combo.chosen(valueAt(index))
}
