import QtQuick
import QtQuick.Layouts

import FourclipUi

// Limite de banda do envio em Mbps (o C++ guarda em kbps; 0 = sem limite). Vazio tira o limite.
FormField {
    id: field

    required property CloudSettingsController cloud
    readonly property int kbps: cloud.settings.bandwidthKbps || 0

    label: qsTr("Limite de banda do envio")
    info: qsTr("Deixe uma folga para a transmissão e para a rede da igreja. Vazio envia o mais rápido que a internet deixar.")

    function mbpsText(kbps) {
        return kbps === 0 ? "" : Number(kbps / 1000).toLocaleString(Qt.locale(), "f", kbps % 1000 === 0 ? 0 : 1)
    }

    function kbpsFrom(text) {
        return text.trim().length === 0 ? 0 : Math.round(Number.fromLocaleString(Qt.locale(), text.trim()) * 1000)
    }

    RowLayout {
        spacing: 8

        TTextField {
            id: mbpsInput
            Layout.preferredWidth: 140
            mono: true
            text: field.mbpsText(field.kbps)
            placeholderText: qsTr("Sem limite")
            validator: DoubleValidator { bottom: 0; top: 10000; decimals: 1; notation: DoubleValidator.StandardNotation }
            Accessible.name: qsTr("Limite de banda do envio em Mbps")
            onEditingFinished: field.cloud.update({ bandwidthKbps: field.kbpsFrom(text) })
            // Ao sair do campo, mostra o que ficou valendo ("0" vira vazio, "Sem limite"; texto
            // inválido volta). Depois do editingFinished, por isso o callLater.
            function showSaved() { text = Qt.binding(() => field.mbpsText(field.kbps)) }
            onActiveFocusChanged: if (!activeFocus) Qt.callLater(mbpsInput.showSaved)
        }
        Text {
            text: qsTr("Mbps")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 13
        }
    }
}
