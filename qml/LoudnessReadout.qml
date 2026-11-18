pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Loudness do program em LUFS (curta, 3 s), com cor pela faixa (baixo / bom / alto).
// Fica sob o program, à esquerda da linha de estado.
RowLayout {
    id: root

    readonly property ProgramLoudness loudness: App.loudness
    readonly property color tone: {
        switch (loudness.range) {
        case ProgramLoudness.Low: return Theme.warning
        case ProgramLoudness.Good: return Theme.success
        case ProgramLoudness.High: return Theme.program
        default: return Theme.textTertiary
        }
    }

    // "-14.2" com sinal de menos tipográfico e o separador decimal do idioma.
    function formatLufs(value: real, decimals: int): string {
        return Number(value).toLocaleString(Qt.locale(), "f", decimals).replace("-", "−")
    }

    readonly property string valueText: loudness.hasSignal ? qsTr("%1 LUFS").arg(formatLufs(loudness.shortTerm, 1))
                                                           : "—"

    spacing: 6

    Accessible.role: Accessible.StaticText
    Accessible.name: loudness.hasSignal ? qsTr("Loudness do program: %1").arg(valueText)
                                        : qsTr("Loudness do program: sem áudio")

    // Ícone de onda: barras de alturas diferentes, na cor da faixa.
    Row {
        Layout.alignment: Qt.AlignVCenter
        spacing: 2

        Repeater {
            model: [4, 9, 12, 7, 3]

            Rectangle {
                required property int modelData
                anchors.verticalCenter: parent ? parent.verticalCenter : undefined
                width: 2
                height: modelData
                radius: 1
                color: root.tone
            }
        }
    }

    Text {
        text: root.valueText
        color: root.loudness.hasSignal ? root.tone : Theme.textTertiary
        font.family: Theme.mono
        font.pixelSize: 11
        font.weight: Font.DemiBold
        // Largura fixa para "−14,2 LUFS": o número muda sem empurrar a linha de estado.
        Layout.minimumWidth: widthProbe.advanceWidth

        TextMetrics {
            id: widthProbe
            font.family: Theme.mono
            font.pixelSize: 11
            font.weight: Font.DemiBold
            text: qsTr("%1 LUFS").arg("−88,8")
        }
    }

    InfoTip {
        Layout.alignment: Qt.AlignVCenter
        text: qsTr("Loudness do program nos últimos 3 segundos (EBU R128). Plataformas como YouTube normalizam em torno de %1 LUFS: verde está na faixa boa (%2 a %3), amarelo está baixo e vermelho está alto.")
                  .arg(root.formatLufs(root.loudness.target, 0))
                  .arg(root.formatLufs(root.loudness.lowBelow, 0))
                  .arg(root.formatLufs(root.loudness.highAbove, 0))
    }
}
