pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Estado sob o program, discreto: FTB (aceso quando a saída está no preto) e para onde o
// program está indo agora (telão, gravação, transmissão).
RowLayout {
    id: root

    spacing: 10

    component Tag: Text {
        property bool lit: true
        property color tone: Theme.textSecondary

        color: lit ? tone : Theme.textTertiary
        opacity: lit ? 1.0 : 0.6
        font.family: Theme.sans
        font.pixelSize: 11
        font.weight: lit ? Font.DemiBold : Font.Normal
        font.letterSpacing: 0.4
    }

    RowLayout {
        spacing: 4
        Accessible.role: Accessible.StaticText
        Accessible.name: App.switcher.fadeToBlack ? qsTr("Fade to black ligado") : qsTr("Fade to black desligado")

        Rectangle {
            implicitWidth: 7
            implicitHeight: 7
            radius: 4
            color: App.switcher.fadeToBlack ? Theme.program : "transparent"
            border.color: App.switcher.fadeToBlack ? Theme.program : Theme.textTertiary
        }

        Tag {
            text: qsTr("FTB")
            lit: App.switcher.fadeToBlack
            tone: Theme.dangerText
        }
    }

    Rectangle { implicitWidth: 1; implicitHeight: 12; color: Theme.panelBorder }

    Tag {
        visible: App.externalOutputs.screenOutputShowing
        text: qsTr("Telão")
        tone: Theme.accentText
    }

    Tag {
        visible: App.output.recording
        text: qsTr("Gravando")
        tone: Theme.dangerText
    }

    Tag {
        visible: App.output.streaming
        text: qsTr("Ao vivo")
        tone: Theme.dangerText
    }

    Tag {
        visible: !App.externalOutputs.screenOutputShowing && !App.output.recording && !App.output.streaming
        text: qsTr("Sem saída externa")
        lit: false
    }

    Item { Layout.fillWidth: true }
}
