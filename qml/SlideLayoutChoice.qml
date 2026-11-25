pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Modelo do input Título (slideLayout no rascunho, SlideLayouts no C++): tela cheia ou lower third
// (faixa embaixo, resto transparente para ir por cima da câmera). Mockup AddTitle, seção MODELOS.
FormField {
    id: root

    property InputDraftState form
    readonly property string current: form ? form.value("slideLayout", "fullScreen") : "fullScreen"

    label: qsTr("Modelo")
    info: qsTr("Lower third ocupa só uma faixa embaixo: use como Overlay 1–4 para aparecer por cima de qualquer câmera.")

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        Repeater {
            model: [{ key: "lowerThird", label: qsTr("Lower third"), hint: qsTr("Nome e cargo, embaixo") },
                    { key: "fullScreen", label: qsTr("Tela cheia"), hint: qsTr("Título e subtítulo no meio") }]

            TChoiceButton {
                required property var modelData
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                implicitHeight: 52
                text: modelData.label
                subtitle: modelData.hint
                chosen: modelData.key === root.current
                Accessible.checkable: true
                Accessible.checked: chosen
                onClicked: root.form.set("slideLayout", modelData.key)
            }
        }
    }

    // Etapa seguinte: modelos HTML (campos marcados no arquivo), aparência e animação de entrada/saída.
    TButton {
        Layout.fillWidth: true
        enabled: false
        text: qsTr("Importar modelo HTML")
        subtitle: qsTr("Em breve")
    }
}
