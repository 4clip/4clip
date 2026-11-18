import QtQuick
import QtQuick.Layouts

// Replay em Configurações › Gravação (design/mockup/Recording): liga, duração guardada, memória
// usada (do C++) e o atalho de salvar, que se muda em Configurações › Atalhos.
SettingsCard {
    id: card

    readonly property var settings: App.recording.settings
    readonly property bool enabledInPreset: settings.replayEnabled === true
    // Ler `shortcuts` liga o texto às mudanças nos atalhos.
    readonly property string saveKeys: App.shortcuts.shortcuts.length >= 0 ? App.shortcuts.keysFor("saveReplay") : ""

    signal changeShortcutRequested()

    title: qsTr("Replay (últimos segundos)")
    description: qsTr("Guarda sempre os últimos segundos do program na memória. Aperte o atalho para salvar aquele momento, como um batismo.")

    TSwitchRow {
        Layout.fillWidth: true
        color: Theme.panel
        title: qsTr("Ativar replay")
        status: !card.enabledInPreset ? qsTr("Desligado: nenhum encoder extra em uso.")
              : App.replay.active ? qsTr("Guardando os últimos %1 s do program.").arg(card.settings.replaySeconds)
                                  : qsTr("Ainda não está guardando.")
        checked: card.enabledInPreset
        onToggled: on => App.recording.update({ replayEnabled: on })
    }

    RowLayout {
        Layout.fillWidth: true
        visible: card.enabledInPreset
        spacing: 16

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 6

            TSliderRow {
                label: qsTr("Duração guardada")
                display: qsTr("%1 s").arg(card.settings.replaySeconds)
                from: App.replay.minSeconds
                to: App.replay.maxSeconds
                stepSize: App.replay.stepSeconds
                value: card.settings.replaySeconds
                onMoved: value => App.recording.update({ replaySeconds: Math.round(value) })
            }
            Text {
                Layout.fillWidth: true
                text: qsTr("Usa cerca de %1 MB de memória RAM.").arg(App.replay.megabytes)
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
        }

        ColumnLayout {
            Layout.preferredWidth: 220
            spacing: 6

            Text {
                text: qsTr("Atalho para salvar")
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 11
                font.weight: Font.DemiBold
            }
            RowLayout {
                spacing: 8
                Rectangle {
                    implicitWidth: Math.max(40, keyText.implicitWidth + 20)
                    implicitHeight: 32
                    radius: 6
                    color: Theme.button
                    border.color: Theme.fieldBorder
                    Text {
                        id: keyText
                        anchors.centerIn: parent
                        text: card.saveKeys.length > 0 ? card.saveKeys : qsTr("Sem atalho")
                        color: Theme.text
                        font.family: card.saveKeys.length > 0 ? Theme.mono : Theme.sans
                        font.pixelSize: 13
                        font.weight: Font.DemiBold
                    }
                }
                TButton {
                    implicitHeight: 36
                    textSize: 12
                    text: qsTr("Mudar atalho")
                    fill: "transparent"
                    stroke: "transparent"
                    ink: Theme.accentText
                    onClicked: card.changeShortcutRequested()
                }
            }
        }
    }
}
