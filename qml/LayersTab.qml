pragma ComponentBehavior: Bound

import QtQml.Models
import QtQuick
import QtQuick.Layouts

// Aba do painel de propriedades. Camadas: outros inputs por cima deste.
// Edita o rascunho `form` (InputDraftState); o painel aplica ao vivo. As regras (limite,
// repetição, ciclos) ficam em LayerRules no C++; o rodapé do painel mostra o motivo.
ColumnLayout {
    id: root

    property InputDraftState form

    // Mesmo valor de InputLayer::MaxPerInput; aqui só desabilita o botão (a regra é do C++).
    readonly property int maxLayers: 10
    readonly property var layers: form ? form.value("layers", []) : []

    // Posições prontas do domínio (PlacementPresets): {key, name, placement}.
    readonly property var presets: App.inputLibrary.placementPresets

    // Inputs do projeto que ainda podem virar camada (nem este, nem os já usados).
    readonly property var choices: {
        const used = layers.map(layer => layer.input)
        const list = []
        for (let i = 0; i < projectInputs.count; ++i) {
            const entry = projectInputs.objectAt(i) as ProjectInput
            if (entry && entry.inputId !== form.inputId && used.indexOf(entry.inputId) < 0)
                list.push({ id: entry.inputId, name: entry.name })
        }
        return list
    }

    function presetIndex(placement) {
        const p = placement || {}
        const crop = p.crop || {}
        const near = (a, b) => Math.abs((a === undefined ? 0 : a) - b) < 0.001
        if (!near(p.rotation, 0) || crop.left || crop.top || crop.right || crop.bottom)
            return -1
        return presets.findIndex(preset => near(p.zoom === undefined ? 1 : p.zoom, preset.placement.zoom)
                                 && near(p.panX, preset.placement.panX) && near(p.panY, preset.placement.panY))
    }

    function update(list) {
        form.set("layers", list)
    }

    function add(inputId) {
        update(layers.concat([{ input: inputId, placement: {} }]))
    }

    function move(index, delta) {
        const list = layers.slice()
        const moved = list.splice(index, 1)[0]
        list.splice(index + delta, 0, moved)
        update(list)
    }

    function removeAt(index) {
        const list = layers.slice()
        list.splice(index, 1)
        update(list)
    }

    function applyPreset(index, presetIdx) {
        const list = layers.slice()
        list[index] = { input: list[index].input, placement: presets[presetIdx].placement }
        update(list)
    }

    component ProjectInput: QtObject {
        required property int inputId
        required property string name
    }

    component RowButton: TButton {
        implicitWidth: 36
        implicitHeight: 36
        leftPadding: 0
        rightPadding: 0
    }

    spacing: 20

    Instantiator {
        id: projectInputs
        model: App.inputs
        delegate: ProjectInput {}
    }

    FormSection {
        Layout.fillWidth: true
        title: qsTr("Camadas")
        info: qsTr("Até 10 camadas por input. A camada 1 fica embaixo, logo acima da imagem do próprio input.")

        Text {
            visible: root.layers.length === 0
            Layout.fillWidth: true
            text: qsTr("Nenhuma camada. Adicione outro input para desenhar por cima deste.")
            color: Theme.textTertiary
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.Wrap
        }

        Repeater {
            model: root.layers

            delegate: Rectangle {
                id: row

                required property var modelData
                required property int index

                readonly property string inputName: App.inputs.get(modelData.input).name || qsTr("Input removido")
                readonly property var placement: modelData.placement || {}

                Layout.fillWidth: true
                implicitHeight: 92
                radius: Theme.radiusControl
                color: Theme.card
                border.color: Theme.cardBorder

                GridLayout {
                    anchors.fill: parent
                    anchors.margins: 8
                    columns: 5
                    columnSpacing: 8
                    rowSpacing: 6

                    Rectangle {
                        implicitWidth: 22
                        implicitHeight: 22
                        radius: 5
                        color: Theme.window
                        Text {
                            anchors.centerIn: parent
                            text: row.index + 1
                            color: Theme.text
                            font.family: Theme.sans
                            font.pixelSize: 11
                            font.weight: Font.Bold
                        }
                    }

                    Column {
                        Layout.fillWidth: true
                        spacing: 2
                        Text {
                            width: parent.width
                            text: row.inputName
                            color: Theme.text
                            font.family: Theme.sans
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                            elide: Text.ElideRight
                        }
                        Text {
                            width: parent.width
                            text: qsTr("Centro %1, %2 · %3×")
                                  .arg(Number(row.placement.panX || 0).toLocaleString(Qt.locale(), "f", 2))
                                  .arg(Number(row.placement.panY || 0).toLocaleString(Qt.locale(), "f", 2))
                                  .arg(Number(row.placement.zoom === undefined ? 1 : row.placement.zoom).toLocaleString(Qt.locale(), "f", 2))
                            color: Theme.textSecondary
                            font.family: Theme.sans
                            font.pixelSize: 11
                            elide: Text.ElideRight
                        }
                    }

                    RowButton {
                        text: "↑"
                        enabled: row.index > 0
                        Accessible.name: qsTr("Subir %1").arg(row.inputName)
                        onClicked: root.move(row.index, -1)
                    }
                    RowButton {
                        text: "↓"
                        enabled: row.index < root.layers.length - 1
                        Accessible.name: qsTr("Descer %1").arg(row.inputName)
                        onClicked: root.move(row.index, +1)
                    }
                    RowButton {
                        text: "×"
                        fill: Theme.dangerBg
                        stroke: Theme.dangerBorder
                        ink: Theme.dangerText
                        Accessible.name: qsTr("Remover %1 das camadas").arg(row.inputName)
                        onClicked: root.removeAt(row.index)
                    }

                    TComboBox {
                        Layout.row: 1
                        Layout.column: 1
                        Layout.columnSpan: 4
                        Layout.fillWidth: true
                        model: root.presets
                        currentIndex: root.presetIndex(row.placement)
                        displayText: currentIndex < 0 ? qsTr("Personalizada") : currentText
                        Accessible.name: qsTr("Posição de %1").arg(row.inputName)
                        onActivated: index => root.applyPreset(row.index, index)
                    }
                }
            }
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        TComboBox {
            id: newLayer
            Layout.fillWidth: true
            model: root.choices
            enabled: root.choices.length > 0
            displayText: enabled ? currentText : qsTr("Nenhum outro input disponível")
            Accessible.name: qsTr("Input da nova camada")
        }

        TButton {
            implicitHeight: 40
            text: qsTr("+ Adicionar camada")
            enabled: newLayer.enabled && root.layers.length < root.maxLayers
            onClicked: root.add(newLayer.currentValue)
        }
    }
}
