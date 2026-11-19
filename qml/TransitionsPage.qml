pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Configurações › Transições: os 4 botões do painel de transições (como Transition 1–4 do vMix).
// Escolha um botão em cima e ajuste tipo, duração, direção do Wipe e o Stinger embaixo.
// Tudo vale na hora e vai para o preset.
ColumnLayout {
    id: page

    // Botão em edição (0–3).
    property int selected: 0
    readonly property var button: App.transitions.buttons[selected] || ({})

    spacing: 16

    SettingsPageHeader {
        Layout.fillWidth: true
        title: qsTr("Transições")
        description: qsTr("Os quatro botões do painel entre o preview e o program. O Quick Play e o duplo clique usam o botão 1, a não ser que o input tenha transição própria (nas propriedades do input).")
    }

    SettingsCard {
        Layout.fillWidth: true
        title: qsTr("Botões do painel")
        description: qsTr("Escolha um botão para ajustar. Tipos repetidos ganham número (Stinger 1, Stinger 2), como nos atalhos e na API.")

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Accessible.role: Accessible.Grouping
            Accessible.name: qsTr("Botões de transição")

            Repeater {
                model: App.transitions.buttons

                ColumnLayout {
                    id: slot
                    required property var modelData
                    required property int index
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    spacing: 6

                    Text {
                        Layout.alignment: Qt.AlignHCenter
                        text: qsTr("Botão %1").arg(slot.index + 1)
                        color: Theme.textTertiary
                        font.family: Theme.sans
                        font.pixelSize: 11
                        font.weight: Font.DemiBold
                    }
                    TransitionTile {
                        Layout.fillWidth: true
                        implicitHeight: 48
                        textSize: 13
                        button: slot.modelData
                        chosen: page.selected === slot.index
                        onClicked: page.selected = slot.index
                    }
                }
            }
        }
    }

    SettingsCard {
        Layout.fillWidth: true
        title: qsTr("Botão %1 · %2").arg(page.selected + 1).arg(page.button.name || "")

        FormField {
            Layout.fillWidth: true
            label: qsTr("Tipo")
            info: qsTr("Cut troca na hora. Fade e Merge fundem as imagens. Wipe varre a tela de um lado para o outro. Stinger passa um vídeo por cima da troca.")

            TransitionKindChoice {
                Layout.fillWidth: true
                current: page.button.kind || ""
                onChosen: kind => App.transitions.setField(page.selected, "kind", kind)
            }
        }

        TransitionSpecFields {
            Layout.fillWidth: true
            spec: page.button
            onEdited: (field, value) => App.transitions.setField(page.selected, field, value)
        }
    }
}
