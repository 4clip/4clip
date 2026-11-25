pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import FourclipUi

// Esporte e tempo de jogo no formulário (a aba usa SportCompactFields, em listas): esporte, duração
// de cada período, contagem, melhor de 3/5 sets (vôlei) e quantos períodos (outro esporte).
// `setup`: {sport, periodMinutes, direction, bestOf, periods}; cada mudança sai inteira em
// `edited(setup)`. Trocar de esporte volta aos padrões dele (controller.sportDefaults; o mesmo
// esporte escolhido de novo não muda nada). Os campos de cada esporte, os limites e o texto de
// ajuda vêm do C++ (setupFields, setupLimits, setupHint).
ColumnLayout {
    id: root

    required property var controller
    property var setup: ({})
    signal edited(var setup)

    readonly property var fields: controller.setupFields(setup.sport || "")
    readonly property var limits: controller.setupLimits

    function changed(key, value) {
        const copy = Object.assign({}, root.setup)
        copy[key] = value
        root.edited(copy)
    }

    spacing: 20

    FormSection {
        Layout.fillWidth: true
        title: qsTr("Esporte")

        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            Accessible.role: Accessible.Grouping
            Accessible.name: qsTr("Esporte")

            Repeater {
                model: root.controller.sportOptions

                TChoiceButton {
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    implicitHeight: 52
                    text: modelData.label
                    subtitle: modelData.hint
                    chosen: root.setup.sport === modelData.key
                    Accessible.checkable: true
                    Accessible.checked: chosen
                    onClicked: {
                        if (modelData.key !== root.setup.sport)
                            root.edited(root.controller.sportDefaults(modelData.key))
                    }
                }
            }
        }
    }

    FormSection {
        Layout.fillWidth: true
        title: qsTr("Tempo de jogo")

        RowLayout {
            Layout.fillWidth: true
            visible: root.fields.periodMinutes || root.fields.direction
            spacing: 16

            FormField {
                visible: root.fields.periodMinutes
                label: qsTr("Duração de cada período")

                RowLayout {
                    spacing: 8

                    TTextField {
                        Layout.preferredWidth: 72
                        mono: true
                        text: String(root.setup.periodMinutes || "")
                        validator: IntValidator { bottom: root.limits.minMinutes; top: root.limits.maxMinutes }
                        Accessible.name: qsTr("Duração de cada período, em minutos")
                        onEditingFinished: {
                            if (acceptableInput)
                                root.changed("periodMinutes", parseInt(text, 10))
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
                visible: root.fields.direction
                label: qsTr("Contagem")

                // Uma embaixo da outra: lado a lado, os rótulos longos eram cortados.
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    TChoiceButton {
                        Layout.fillWidth: true
                        text: qsTr("Progressiva (0:00 para cima)")
                        chosen: root.setup.direction === "up"
                        onClicked: root.changed("direction", "up")
                    }
                    TChoiceButton {
                        Layout.fillWidth: true
                        text: qsTr("Regressiva (até 0:00)")
                        chosen: root.setup.direction === "down"
                        onClicked: root.changed("direction", "down")
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            visible: root.fields.bestOf
            spacing: 6

            Repeater {
                model: root.limits.bestOfOptions

                TChoiceButton {
                    required property int modelData
                    Layout.fillWidth: true
                    text: qsTr("Melhor de %1 sets").arg(modelData)
                    chosen: root.setup.bestOf === modelData
                    onClicked: root.changed("bestOf", modelData)
                }
            }
        }

        FormField {
            Layout.fillWidth: true
            visible: root.fields.periods
            label: qsTr("Quantos períodos")

            RowLayout {
                spacing: 6

                Repeater {
                    model: root.limits.periodOptions

                    TChoiceButton {
                        required property int modelData
                        implicitWidth: 48
                        text: String(modelData)
                        chosen: root.setup.periods === modelData
                        Accessible.name: qsTr("Quantos períodos: %1").arg(modelData)
                        onClicked: root.changed("periods", modelData)
                    }
                }
            }
        }

        Text {
            Layout.fillWidth: true
            text: root.controller.setupHint(root.setup)
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
    }
}
