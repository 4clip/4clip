pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// "QUANDO O SOM SAI" de um input: "Segue o vídeo" ou "Sempre ligado" (escolha única). "Sempre
// ligado" fica desligado até o motor tocar os inputs fora do program (etapa 3 do desenho).
ColumnLayout {
    id: choice

    property string name
    property int mode: 0 // InputAudio::Mode
    signal chosen(int mode)

    spacing: 6

    RowLayout {
        spacing: 6
        Text {
            text: qsTr("QUANDO O SOM SAI")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11
            font.weight: Font.Bold
            font.letterSpacing: 1.2
        }
        InfoTip {
            text: qsTr("Segue o vídeo: só sai quando %1 está no program ou num overlay. Sempre ligado: sai sempre que tocar, mesmo com outro vídeo na tela.").arg(choice.name)
        }
    }
    RowLayout {
        spacing: 6
        TChoiceButton {
            Layout.fillWidth: true
            text: qsTr("Segue o vídeo")
            chosen: choice.mode === 0
            onClicked: choice.chosen(0)
        }
        TChoiceButton {
            Layout.fillWidth: true
            enabled: App.inputAudio.alwaysOnAvailable
            text: qsTr("Sempre ligado")
            chosen: choice.mode === 1
            onClicked: choice.chosen(1)
        }
    }
    Text {
        Layout.fillWidth: true
        visible: !App.inputAudio.alwaysOnAvailable
        text: qsTr("Tocar fora do ar chega numa próxima versão.")
        color: Theme.textTertiary
        font.family: Theme.sans
        font.pixelSize: 11
        wrapMode: Text.WordWrap
    }
}
