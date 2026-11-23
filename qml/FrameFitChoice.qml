pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Enquadramento da fonte de vídeo no quadro do input (settings "frameFit", FrameFits no C++),
// como no vMix. Topo da aba Posição: primeiro como a fonte ocupa o quadro, depois o zoom.
// Os ids vão gravados nos presets; o marcado é o que o motor aplica (InputsController::frameFitOf:
// ausente ou desconhecido vale "fit").
FormField {
    id: root

    property InputDraftState form
    readonly property string current: App.inputLibrary.frameFitOf(form ? form.draft.settings || {} : {})

    label: qsTr("Enquadramento")
    info: qsTr("Como a imagem ocupa o quadro do input. Zoom e posição abaixo valem por cima disto.")

    GridLayout {
        Layout.fillWidth: true
        columns: 2
        columnSpacing: 8
        rowSpacing: 8

        Repeater {
            model: [
                { id: "fit", name: qsTr("Ajustar"), hint: qsTr("Mostra tudo, sem cortar") },
                { id: "fill", name: qsTr("Preencher"), hint: qsTr("Cobre a tela, corta sobras") },
                { id: "stretch", name: qsTr("Esticar"), hint: qsTr("Ocupa tudo, pode deformar") },
                { id: "original", name: qsTr("Tamanho original"), hint: qsTr("Pixel a pixel, no centro") }
            ]

            delegate: TButton {
                required property var modelData
                readonly property bool selected: root.current === modelData.id

                Layout.fillWidth: true
                Layout.preferredWidth: 1
                text: modelData.name
                subtitle: modelData.hint
                fill: selected ? Theme.selected : Theme.button
                stroke: selected ? Theme.accent : Theme.fieldBorder
                Accessible.checkable: true
                Accessible.checked: selected
                onClicked: root.form.setSetting("frameFit", modelData.id)
            }
        }
    }
}
