pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Cartão de um preset na tela de presets: miniatura, nome, quando, inputs, formato, pasta
// e selos (abre ao iniciar, arquivos faltando). Clique seleciona; duplo clique abre.
Rectangle {
    id: card

    required property var preset
    property bool selected: false
    signal chosen
    signal openRequested

    readonly property int tileCount: 8

    implicitHeight: body.implicitHeight + 20
    radius: Theme.radiusCard
    color: selected ? Theme.selected : Theme.panel
    border.color: selected ? Theme.accent : Theme.panelBorder
    border.width: selected ? 2 : 1

    Accessible.role: Accessible.Button
    Accessible.name: card.preset.name

    ColumnLayout {
        id: body
        anchors.fill: parent
        anchors.margins: 10
        spacing: 8

        // Miniatura: um quadrinho por input (até 8), como a grade do switcher.
        Grid {
            Layout.fillWidth: true
            columns: 4
            spacing: 4
            Repeater {
                model: card.tileCount
                Rectangle {
                    required property int index
                    width: (body.width - 12) / 4
                    height: width * 9 / 16
                    radius: 3
                    color: index < card.preset.inputs ? Theme.button : Theme.frame
                    border.color: Theme.cardBorder
                }
            }
        }

        Text {
            Layout.fillWidth: true
            text: card.preset.name
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 14
            font.weight: Font.DemiBold
            elide: Text.ElideRight
        }
        Text {
            Layout.fillWidth: true
            text: (card.preset.inputs === 1 ? qsTr("%1 · 1 input · %2") : qsTr("%1 · %3 inputs · %2"))
                  .arg(card.preset.when).arg(card.preset.format).arg(card.preset.inputs)
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            elide: Text.ElideRight
        }
        Text {
            Layout.fillWidth: true
            text: card.preset.folder
            color: Theme.textTertiary
            font.family: Theme.mono
            font.pixelSize: 11
            elide: Text.ElideMiddle
        }

        Flow {
            Layout.fillWidth: true
            spacing: 6
            visible: card.preset.autoOpen || card.preset.missing > 0

            Badge { visible: card.preset.autoOpen; text: qsTr("ABRE AO INICIAR"); ink: Theme.accentTextStrong }
            Badge {
                visible: card.preset.missing > 0
                text: card.preset.missing === 1 ? qsTr("1 ARQUIVO FALTANDO")
                                                : qsTr("%1 ARQUIVOS FALTANDO").arg(card.preset.missing)
                ink: Theme.warning
            }
        }
    }

    TapHandler {
        onTapped: card.chosen()
        onDoubleTapped: card.openRequested()
    }

    component Badge: Rectangle {
        id: badge
        property alias text: label.text
        property color ink
        implicitWidth: label.implicitWidth + 12
        implicitHeight: 20
        radius: 4
        color: "transparent"
        border.color: badge.ink
        Text {
            id: label
            anchors.centerIn: parent
            color: badge.ink
            font.family: Theme.sans
            font.pixelSize: 10
            font.weight: Font.Bold
            font.letterSpacing: 0.8
        }
    }
}
