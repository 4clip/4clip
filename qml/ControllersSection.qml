pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Configurações › Atalhos e controladores › Controladores detectados (design/mockup/Shortcuts):
// aparelhos MIDI conectados e os desligados que têm atalhos. Os pads entram nos atalhos pelo
// "Gravar" do editor.
ColumnLayout {
    id: section

    // Texto da linha de um aparelho MIDI, com o plural escrito por extenso.
    function midiDetail(device) {
        const count = device.shortcutCount
        if (!device.connected)
            return count === 1 ? qsTr("Conecte o cabo USB. O atalho dele continua salvo e volta a funcionar ao reconectar.")
                               : qsTr("Conecte o cabo USB. Os %1 atalhos dele continuam salvos e voltam a funcionar ao reconectar.").arg(count)
        if (count === 0)
            return qsTr("Use “+ Novo atalho” e toque um pad para ligar uma função.")
        return count === 1 ? qsTr("1 atalho ligado. Use “+ Novo atalho” e toque um pad para ligar outro.")
                           : qsTr("%1 atalhos ligados. Use “+ Novo atalho” e toque um pad para ligar outro.").arg(count)
    }

    spacing: 10

    RowLayout {
        Layout.fillWidth: true
        spacing: 6

        Text {
            Layout.fillWidth: true
            text: qsTr("CONTROLADORES DETECTADOS")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11
            font.weight: Font.Bold
            font.letterSpacing: 1.2
        }
        TButton {
            text: App.midi.scanned ? qsTr("Procurado agora há pouco") : qsTr("Procurar dispositivos")
            onClicked: App.midi.rescan()
        }
    }

    Repeater {
        model: App.midi.devices
        ControllerDeviceRow {
            required property var modelData
            Layout.fillWidth: true
            name: modelData.name
            model: qsTr("Controlador MIDI")
            connected: modelData.connected
            status: modelData.connected ? qsTr("Conectado") : qsTr("Desconectado")
            detail: section.midiDetail(modelData)
        }
    }

    Text {
        visible: App.midi.devices.length === 0
        Layout.fillWidth: true
        text: qsTr("Nenhum controlador MIDI encontrado. Conecte o aparelho pelo USB e clique em “Procurar dispositivos”.")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 13
        wrapMode: Text.WordWrap
    }

    // Etapa 5: Stream Deck e X-keys entram com os próprios drivers (HID); por enquanto só aparecem.
    Repeater {
        model: [{ name: "Stream Deck", model: qsTr("Elgato · botões com tela") },
                { name: "X-keys", model: qsTr("P.I. Engineering · teclas programáveis") }]
        ControllerDeviceRow {
            required property var modelData
            Layout.fillWidth: true
            enabled: false
            opacity: 0.45
            name: modelData.name
            model: modelData.model
            status: qsTr("Em breve")
            detail: qsTr("Chega numa próxima etapa, ligado às mesmas funções.")
        }
    }
}
