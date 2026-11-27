pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// "QUAIS ENTRADAS": só para aparelhos com mais de 2 entradas (interface de 4, 8...). Ainda
// desligada: a captura de áudio da libobs (coreaudio, wasapi, pulse) não escolhe canal e todo
// canal usa as entradas 1 e 2. etapa: filtro de mapa de canais no ObsEngine (ESPEC.md, item 7).
ColumnLayout {
    id: choice

    property int inputs: 2

    visible: inputs > 2
    enabled: false
    spacing: 6

    Text {
        text: qsTr("QUAIS ENTRADAS")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 11
        font.weight: Font.Bold
        font.letterSpacing: 1.2
    }
    Flow {
        Layout.fillWidth: true
        spacing: 6
        opacity: 0.45

        Repeater {
            // Os 2 primeiros pares, como no desenho; o resto entra com a etapa.
            model: Math.min(2, Math.floor(choice.inputs / 2))

            TChoiceButton {
                required property int index
                implicitHeight: 36
                textSize: 12
                chosen: index === 0
                text: qsTr("Entradas %1 e %2").arg(index * 2 + 1).arg(index * 2 + 2)
            }
        }
    }
    Text {
        Layout.fillWidth: true
        text: qsTr("Por enquanto o canal usa as entradas 1 e 2.")
        color: Theme.textTertiary
        font.family: Theme.sans
        font.pixelSize: 11
        wrapMode: Text.WordWrap
    }
}
