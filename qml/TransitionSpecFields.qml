pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Ajustes de uma transição, conforme o tipo: duração (menos no Cut), direção do Wipe e os campos
// do Stinger. `spec` no formato de App.transitions.buttons; cada mudança sai em
// `edited(campo, valor)` com os nomes de campo de App.transitions.setField.
ColumnLayout {
    id: fields

    property var spec: ({})
    signal edited(string field, var value)

    readonly property string kind: spec.kind || ""

    // Da onde a imagem nova entra.
    readonly property var directions: [
        { id: "left", arrow: "→", name: qsTr("Da esquerda") },
        { id: "right", arrow: "←", name: qsTr("Da direita") },
        { id: "up", arrow: "↓", name: qsTr("De cima") },
        { id: "down", arrow: "↑", name: qsTr("De baixo") }
    ]

    spacing: 14

    TSliderRow {
        id: duration
        visible: fields.kind !== "Cut"
        label: fields.kind === "Stinger" ? qsTr("Duração sem o vídeo") : qsTr("Duração")
        info: fields.kind === "Stinger"
              ? qsTr("O Stinger dura o tempo do vídeo. Esta duração vale só se o vídeo faltar e a troca for feita com Fade.")
              : qsTr("Tempo da troca, do começo ao fim.")
        display: qsTr("%1 s").arg(Number(duration.value / 1000).toLocaleString(Qt.locale(), "f", 1))
        from: App.transitions.minDurationMs
        to: App.transitions.maxDurationMs
        stepSize: 100
        value: fields.spec.durationMs || 0
        onMoved: newValue => fields.edited("durationMs", Math.round(newValue))
    }

    FormField {
        visible: fields.kind === "Wipe"
        Layout.fillWidth: true
        label: qsTr("Direção")

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Accessible.role: Accessible.Grouping
            Accessible.name: qsTr("Direção do Wipe")

            Repeater {
                model: fields.directions

                TChoiceButton {
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: qsTr("%1  %2").arg(modelData.arrow).arg(modelData.name)
                    chosen: fields.spec.wipeDirection === modelData.id
                    Accessible.name: modelData.name
                    onClicked: fields.edited("wipeDirection", modelData.id)
                }
            }
        }
    }

    StingerFields {
        visible: fields.kind === "Stinger"
        Layout.fillWidth: true
        spec: fields.spec
        onEdited: (field, value) => fields.edited(field, value)
    }
}
