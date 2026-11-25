import QtQuick
import QtQuick.Layouts
import FourclipUi

// Um time no formulário: cabeçalho (cor, "Casa", "Fica à esquerda"), nome, sigla e cor.
// `team`: {name, short, color}; cada mudança sai inteira em `edited(team)`.
Rectangle {
    id: root

    required property var controller
    property var team: ({})
    property string title: ""
    property string where: ""
    signal edited(var team)

    function changed(key, value) {
        const copy = Object.assign({}, root.team)
        copy[key] = value
        root.edited(copy)
    }

    implicitHeight: column.implicitHeight + 28
    radius: Theme.radiusCard
    color: Theme.card
    border.color: Theme.cardBorder

    ColumnLayout {
        id: column
        anchors.fill: parent
        anchors.margins: 14
        spacing: 12

        RowLayout {
            spacing: 8

            Rectangle {
                implicitWidth: 12
                implicitHeight: 12
                radius: 3
                color: root.team.color || Theme.fieldBorder
            }
            Text {
                text: root.title
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }
            Item { Layout.fillWidth: true }
            Text {
                text: root.where
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            FormField {
                Layout.fillWidth: true
                label: qsTr("Nome do time")

                TTextField {
                    Layout.fillWidth: true
                    text: root.team.name || ""
                    Accessible.name: qsTr("Nome do time %1").arg(root.title)
                    onEditingFinished: root.changed("name", text.trim())
                }
            }
            FormField {
                Layout.preferredWidth: 88
                label: qsTr("Sigla")

                TTextField {
                    Layout.fillWidth: true
                    mono: true
                    maximumLength: 4
                    text: root.team.short || ""
                    Accessible.name: qsTr("Sigla do time %1").arg(root.title)
                    font.capitalization: Font.AllUppercase
                    onEditingFinished: root.changed("short", text.trim().toUpperCase())
                }
            }
        }

        FormField {
            Layout.fillWidth: true
            label: qsTr("Cor")

            ColorSwatches {
                Layout.fillWidth: true
                controller: root.controller
                colors: root.controller.teamColors
                current: root.team.color || ""
                groupName: qsTr("Cor do time %1").arg(root.title)
                onChosen: picked => root.changed("color", picked)
            }
        }
    }
}
