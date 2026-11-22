import QtQuick

import TakeUi

// Escolha da mixagem de uma saída (fones, destino de transmissão, gravação): o Master e os buses
// ativos de Configurações › Áudio. Um bus desligado não está na lista: a caixa mostra o Master,
// que é o que vale de fato (AudioSettings::effectiveMix).
TComboBox {
    id: combo

    required property int mix
    signal chosen(int choice)

    readonly property var activeBuses: App.audioSettings.activeBuses

    function choices() {
        const list = [{ id: 0, name: qsTr("Master") }]
        for (const bus of combo.activeBuses)
            list.push({ id: bus.mix, name: bus.name.length > 0 ? qsTr("Bus %1 · %2").arg(bus.letter).arg(bus.name)
                                                               : qsTr("Bus %1").arg(bus.letter) })
        return list
    }

    model: choices()
    // Ler `count` refaz a conta quando a lista chega.
    currentIndex: count > 0 ? Math.max(0, indexOfValue(mix)) : -1
    onActivated: index => combo.chosen(valueAt(index))
}
