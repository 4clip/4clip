pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Configurações › Gravação (design/mockup/Recording): formato, qualidade, pasta, nome do
// arquivo, divisão, MultiCorder, replay, envio para a nuvem e espaço em disco. Vale a partir
// da próxima gravação (o envio para a nuvem é deste computador, menos o destino do preset).
ColumnLayout {
    id: page

    // "Mudar atalho" do replay leva a outra página das Configurações (quem troca é o diálogo).
    signal pageRequested(string key)

    readonly property var recording: App.recording
    readonly property var settings: recording.settings

    spacing: 20

    function set(field, value) {
        const fields = {}
        fields[field] = value
        recording.update(fields)
    }

    Component.onCompleted: recording.refresh()

    Column {
        Layout.fillWidth: true
        spacing: 4
        Text {
            text: qsTr("Gravação e MultiCorder")
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 20
            font.weight: Font.DemiBold
        }
        Text {
            width: parent.width
            text: qsTr("Grave o program (o que vai ao ar) e, se quiser, cada câmera em um arquivo separado para editar depois. Vale a partir da próxima gravação.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 13
            wrapMode: Text.WordWrap
        }
    }

    FormSection {
        Layout.fillWidth: true
        title: qsTr("Gravação do program")

        FormField {
            Layout.fillWidth: true
            label: qsTr("Qualidade")
            status: qsTr("Ocupa %1 GB por hora de evento.")
                    .arg(Number(page.recording.gigabytesPerHour).toLocaleString(Qt.locale(), "f", 1))

            TComboBox {
                Layout.fillWidth: true
                model: [{ id: "high", name: qsTr("Alta · H.264 · 12 Mbps (recomendado)") },
                        { id: "economy", name: qsTr("Econômica · H.264 · 6 Mbps") },
                        { id: "hevc", name: qsTr("Alta eficiência · HEVC · 8 Mbps") },
                        { id: "edit", name: qsTr("Edição · ProRes 422 Proxy · 45 Mbps") }]
                currentIndex: count > 0 ? indexOfValue(page.settings.quality) : -1
                Accessible.name: qsTr("Qualidade da gravação")
                onActivated: page.set("quality", currentValue)
            }
        }

        FormField {
            Layout.fillWidth: true
            label: qsTr("Formato")
            info: qsTr("MP4 abre em qualquer computador e celular. MOV é melhor para editar no Final Cut ou DaVinci.")
            status: page.recording.proResOnlyMov ? qsTr("ProRes só grava em MOV.") : ""

            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                TChoiceButton {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: qsTr("MP4")
                    enabled: !page.recording.proResOnlyMov
                    chosen: page.settings.container === "mp4" && !page.recording.proResOnlyMov
                    onClicked: page.set("container", "mp4")
                }
                TChoiceButton {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: qsTr("MOV")
                    chosen: page.settings.container === "mov" || page.recording.proResOnlyMov
                    onClicked: page.set("container", "mov")
                }
            }
        }

        // Não está no mockup Recording: Configurações › Áudio diz que o Master vai para a
        // gravação "a menos que você escolha outro bus", e a escolha fica aqui.
        FormField {
            Layout.fillWidth: true
            label: qsTr("Mixagem do áudio")
            info: qsTr("O Master leva tudo. Um bus leva só os canais do mixer enviados a ele; o som de vídeos, páginas e vinhetas fica só no Master, e o limiter do Master não passa para o bus. Vale para o program, o MultiCorder e o replay.")
            status: page.recording.audioMixEffective !== page.settings.audioMix
                    ? qsTr("O bus escolhido está desligado: vai o Master.") : ""
            statusIsWarning: true

            AudioMixCombo {
                Layout.fillWidth: true
                mix: page.settings.audioMix
                Accessible.name: qsTr("Mixagem do áudio da gravação")
                onChosen: choice => page.set("audioMix", choice)
            }
        }

        RecordingFileFields {
            Layout.fillWidth: true
            settings: page.settings
            onFieldChanged: (field, value) => page.set(field, value)
        }

        RecordingSplitField {
            Layout.fillWidth: true
            settings: page.settings
            onFieldChanged: (field, value) => page.set(field, value)
        }
    }

    RecordingIsoCard { Layout.fillWidth: true }

    RecordingReplayCard {
        Layout.fillWidth: true
        onChangeShortcutRequested: page.pageRequested("atalhos")
    }

    RecordingCloudCard { Layout.fillWidth: true }

    RecordingCloudRulesCard {
        Layout.fillWidth: true
        visible: App.cloudSettings.settings.enabled === true
    }

    RecordingCloudQueueCard {
        Layout.fillWidth: true
        visible: App.cloudSettings.settings.enabled === true || App.cloudUpload.uploads.count > 0
    }

    RecordingDiskCard { Layout.fillWidth: true }
}
