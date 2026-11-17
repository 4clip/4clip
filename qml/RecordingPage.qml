pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Configurações › Gravação (design/mockup/Recording): formato, qualidade, pasta, nome do
// arquivo, divisão e espaço em disco. Vale a partir da próxima gravação.
ColumnLayout {
    id: page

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
            text: qsTr("Gravação")
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 20
            font.weight: Font.DemiBold
        }
        Text {
            width: parent.width
            text: qsTr("Grava o program, o que vai ao ar, num arquivo no computador. Vale a partir da próxima gravação.")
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
            status: qsTr("Ocupa %1 GB por hora de culto.")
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

    // Etapa futura: MultiCorder (cada input em arquivo próprio) e Replay (últimos segundos).
    FormSection {
        Layout.fillWidth: true
        title: qsTr("MultiCorder e replay")

        TSwitchRow {
            Layout.fillWidth: true
            title: qsTr("MultiCorder (ISO)")
            info: qsTr("Grava cada câmera marcada em seu próprio arquivo, sem transições nem textos. Ideal para editar a pregação depois.")
            enabled: false
            opacity: 0.45
        }
        TSwitchRow {
            Layout.fillWidth: true
            title: qsTr("Replay (últimos segundos)")
            info: qsTr("Guarda sempre os últimos segundos do program para salvar um momento com um atalho, como um batismo.")
            enabled: false
            opacity: 0.45
        }
    }

    RecordingDiskCard { Layout.fillWidth: true }
}
