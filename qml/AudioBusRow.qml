import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

import FourclipUi

// Linha da tabela de buses auxiliares: letra, nome, saída física, uso e ativo.
Rectangle {
    id: row

    required property var modelData // {letter, mix, name, active, outputDevice}
    required property var usage     // {letter, channels, headphones} (AudioRouting.busUsage)
    required property var outputUse // {letter, mix, streaming, recording} (BusOutputUse.busUse)
    required property AudioSettingsController audio

    // "transmissão · gravação · 2 canais · fones · saída física": quem usa o bus. As saídas vêm
    // primeiro: são elas que travam o desligamento, e a coluna estreita corta o fim.
    function usageText() {
        if (!modelData.active)
            return qsTr("Desligado")
        const parts = []
        if (outputUse && outputUse.streaming)
            parts.push(qsTr("transmissão"))
        if (outputUse && outputUse.recording)
            parts.push(qsTr("gravação"))
        const channels = usage ? usage.channels : 0
        if (channels > 0)
            parts.push(channels === 1 ? qsTr("1 canal") : qsTr("%1 canais").arg(channels))
        if (usage && usage.headphones)
            parts.push(qsTr("fones"))
        if (modelData.outputDevice.length > 0)
            parts.push(qsTr("saída física"))
        return parts.length > 0 ? parts.join(" · ") : qsTr("Sem uso no momento")
    }

    implicitHeight: 48
    color: "transparent"

    Rectangle {
        anchors.top: parent.top
        width: parent.width
        height: 1
        color: Theme.cardBorder
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        spacing: 12

        Item {
            Layout.preferredWidth: 48
            Layout.preferredHeight: 28
            Rectangle {
                width: 28
                height: 28
                radius: 6
                color: row.modelData.active ? Theme.selected : Theme.panelBorder
                Text {
                    anchors.centerIn: parent
                    text: row.modelData.letter
                    color: row.modelData.active ? Theme.accentTextStrong : Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 12
                    font.weight: Font.Bold
                }
            }
        }
        // Larguras iguais às do cabeçalho em AudioBusesCard (mockup: 48px 1fr 1.3fr 140px 64px).
        TTextField {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.horizontalStretchFactor: 10
            text: row.modelData.name
            placeholderText: qsTr("Bus %1").arg(row.modelData.letter)
            Accessible.name: qsTr("Nome do bus %1").arg(row.modelData.letter)
            onEditingFinished: row.audio.updateBus(row.modelData.letter, { name: text })
        }
        AudioOutputCombo {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.horizontalStretchFactor: 13
            audio: row.audio
            deviceId: row.modelData.outputDevice
            noneLabel: qsTr("Nenhuma (uso interno)")
            Accessible.name: qsTr("Saída do bus %1").arg(row.modelData.letter)
            onChosen: id => row.audio.updateBus(row.modelData.letter, { outputDevice: id })
        }
        Text {
            id: usageLabel
            Layout.preferredWidth: 140
            text: row.usageText()
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            elide: Text.ElideRight
            // Cortado: o texto inteiro aparece ao passar o mouse.
            ToolTip.visible: usageHover.hovered && truncated
            ToolTip.delay: 300
            ToolTip.text: text
            HoverHandler { id: usageHover }
        }
        Item {
            Layout.preferredWidth: 64
            Layout.fillHeight: true
            TSwitch {
                anchors.verticalCenter: parent.verticalCenter
                checked: row.modelData.active
                Accessible.name: qsTr("Ativar bus %1").arg(row.modelData.letter)
                onToggled: {
                    row.audio.updateBus(row.modelData.letter, { active: checked })
                    // Recusado (bus no ar): volta a mostrar o estado real.
                    checked = Qt.binding(() => row.modelData.active)
                }
            }
        }
    }
}
