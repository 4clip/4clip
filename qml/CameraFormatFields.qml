pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// "Formato do vídeo" da câmera (mockup AddCamera): a resolução pedida ao aparelho, só entre as
// que ele aceita (InputsController::cameraResolutions). Trocar recria a fonte: a câmera reabre.
FormSection {
    id: root

    property InputDraftState form
    readonly property string device: form ? form.setting("device", "") : ""
    readonly property string saved: form ? form.setting("resolution", "auto") : "auto"
    // A que vale nesta câmera (InputsController::effectiveResolution): a gravada que ela não
    // aceita (preset de outro computador) abre na automática, e a tela avisa.
    readonly property string effective: App.inputLibrary.effectiveResolution(device, saved)
    readonly property bool savedRefused: device !== "" && saved !== "auto" && effective !== saved
    // [{id, width, height}], sempre começando pela automática.
    readonly property var resolutions: App.inputLibrary.cameraResolutions(device)
    readonly property var options: resolutions.map(entry => ({
        id: entry.id,
        name: entry.id === "auto" ? qsTr("Automática") : qsTr("%1×%2").arg(entry.width).arg(entry.height)
    }))

    title: qsTr("Formato do vídeo")
    info: qsTr("Deixe em “Automática”: o 4clip usa o que a câmera está enviando. Trocar reabre a câmera, que fica preta por um instante.")

    GridLayout {
        Layout.fillWidth: true
        columns: 3
        columnSpacing: 10

        FormField {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignTop
            label: qsTr("Resolução")
            statusIsWarning: root.savedRefused
            status: root.savedRefused
                    ? qsTr("Esta câmera não aceita %1; usando a automática.").arg(root.saved.replace("x", "×"))
                    : root.device !== "" && root.resolutions.length <= 1
                    ? qsTr("Esta câmera não informa as resoluções; fica na automática.") : ""

            TComboBox {
                Layout.fillWidth: true
                model: root.options
                enabled: root.options.length > 1
                currentIndex: Math.max(0, indexOfValue(root.effective))
                Accessible.name: qsTr("Resolução")
                onActivated: index => root.form.setSetting("resolution", valueAt(index))
            }
        }

        FormField {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignTop
            label: qsTr("Quadros por segundo")

            // Etapa futura: formato manual (use_preset desligado, supported_format e frame_rate do
            // plugin); no modo preset o plugin ignora os quadros por segundo.
            TComboBox {
                Layout.fillWidth: true
                enabled: false
                model: [{ id: "auto", name: qsTr("Automático") }]
                Accessible.name: qsTr("Quadros por segundo")
            }
        }

        FormField {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignTop
            label: qsTr("Formato de pixel")

            // Etapa futura: formato manual (use_preset desligado, supported_format do plugin).
            TComboBox {
                Layout.fillWidth: true
                enabled: false
                model: [{ id: "auto", name: qsTr("Automático") }]
                Accessible.name: qsTr("Formato de pixel")
            }
        }
    }
}
