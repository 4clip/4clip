import QtQuick
import QtQuick.Layouts
import FourclipUi

// "Esporte e tempo" na aba Placar (mockup ScoreboardTab), em listas para caber no painel:
// esporte, duração de cada período, contagem, melhor de 3/5 sets (vôlei) e quantos períodos
// (outro esporte). `setup`: {sport, periodMinutes, direction, bestOf, periods}; cada mudança sai
// inteira em `edited(setup)` e quem usa decide se pede confirmação. revert() volta as listas ao
// `setup` (confirmação cancelada). Os campos de cada esporte e os limites vêm do C++
// (setupFields, setupLimits); o mesmo esporte escolhido de novo não muda nada.
ColumnLayout {
    id: root

    required property var controller
    property var setup: ({})
    signal edited(var setup)

    readonly property var fields: controller.setupFields(setup.sport || "")
    readonly property var limits: controller.setupLimits

    spacing: 10

    function changed(key, value) {
        const copy = Object.assign({}, root.setup)
        copy[key] = value
        root.edited(copy)
    }

    function revert() {
        sportBox.currentIndex = Qt.binding(() => sportBox.count > 0 ? sportBox.indexOfValue(root.setup.sport) : -1)
        directionBox.currentIndex = Qt.binding(() => directionBox.indexOfValue(root.setup.direction))
        bestOfBox.currentIndex = Qt.binding(() => bestOfBox.indexOfValue(root.setup.bestOf))
        periodsBox.currentIndex = Qt.binding(() => periodsBox.indexOfValue(root.setup.periods))
        minutesField.text = Qt.binding(() => String(root.setup.periodMinutes || ""))
    }

    GridLayout {
        Layout.fillWidth: true
        columns: 2
        columnSpacing: 10
        rowSpacing: 10

        FormField {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            label: qsTr("Esporte")

            TComboBox {
                id: sportBox
                Layout.fillWidth: true
                model: root.controller.sportOptions
                textRole: "label"
                valueRole: "key"
                currentIndex: count > 0 ? indexOfValue(root.setup.sport) : -1
                Accessible.name: qsTr("Esporte")
                onActivated: index => {
                    if (valueAt(index) !== root.setup.sport)
                        root.edited(root.controller.sportDefaults(valueAt(index)))
                }
            }
        }
        FormField {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            visible: root.fields.periodMinutes
            label: qsTr("Duração de cada período")

            RowLayout {
                spacing: 6

                TTextField {
                    id: minutesField
                    Layout.preferredWidth: 72
                    mono: true
                    text: String(root.setup.periodMinutes || "")
                    validator: IntValidator { bottom: root.limits.minMinutes; top: root.limits.maxMinutes }
                    Accessible.name: qsTr("Duração de cada período, em minutos")
                    onEditingFinished: {
                        const minutes = parseInt(text, 10)
                        if (acceptableInput && minutes !== root.setup.periodMinutes)
                            root.changed("periodMinutes", minutes)
                    }
                }
                Text {
                    text: qsTr("minutos")
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 12
                }
            }
        }
        FormField {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            visible: root.fields.direction
            label: qsTr("Contagem")

            TComboBox {
                id: directionBox
                Layout.fillWidth: true
                model: [
                    { id: "up", name: qsTr("Progressiva (0:00 para cima)") },
                    { id: "down", name: qsTr("Regressiva (até 0:00)") }
                ]
                currentIndex: indexOfValue(root.setup.direction)
                Accessible.name: qsTr("Contagem")
                onActivated: index => root.changed("direction", valueAt(index))
            }
        }
        FormField {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            visible: root.fields.bestOf
            label: qsTr("Sets")

            TComboBox {
                id: bestOfBox
                Layout.fillWidth: true
                model: root.limits.bestOfOptions.map(sets => ({ id: sets, name: qsTr("Melhor de %1 sets").arg(sets) }))
                currentIndex: indexOfValue(root.setup.bestOf)
                Accessible.name: qsTr("Sets")
                onActivated: index => root.changed("bestOf", valueAt(index))
            }
        }
        FormField {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            visible: root.fields.periods
            label: qsTr("Quantos períodos")

            TComboBox {
                id: periodsBox
                Layout.fillWidth: true
                model: root.limits.periodOptions.map(n => ({ id: n, name: String(n) }))
                currentIndex: indexOfValue(root.setup.periods)
                Accessible.name: qsTr("Quantos períodos")
                onActivated: index => root.changed("periods", valueAt(index))
            }
        }
    }

    Text {
        Layout.fillWidth: true
        text: qsTr("Mudar o esporte ou o tempo com o jogo começado zera o jogo (pede confirmação).")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }
}
