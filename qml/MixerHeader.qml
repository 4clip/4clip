import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Cabeçalho do mixer: "ÁUDIO", quantos inputs estão com o som no ar (vermelho quando algum soa
// sem estar no program), o "+" de canal novo (o único lugar de adicionar canal), o "Desfazer"
// depois de remover um canal (8 s) e os buses ativos.
RowLayout {
    id: header

    // `anchor`: o botão, onde o popover do canal novo abre ao lado.
    signal addRequested(var anchor)

    spacing: 8

    Text {
        text: qsTr("ÁUDIO")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 11
        font.weight: Font.Bold
        font.letterSpacing: 1.2
    }

    Text {
        visible: App.inputSound.onAirCount > 0
        text: qsTr("%1 no ar").arg(App.inputSound.onAirCount)
        color: App.inputSound.offScreenCount > 0 ? Theme.programLabel : Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 11
        font.weight: Font.DemiBold
        HoverHandler { id: countHover }
        ToolTip.visible: countHover.hovered
        ToolTip.delay: 400
        ToolTip.text: App.inputSound.onAirNames.join(", ")
    }

    TButton {
        id: addButton
        enabled: App.audioChannels.canAdd
        // Desenho de 28 px; o alvo clicável tem 36 px (as margens ficam de fora do fundo).
        implicitWidth: 36
        implicitHeight: 36
        leftInset: 4
        rightInset: 4
        topInset: 4
        bottomInset: 4
        leftPadding: 0
        rightPadding: 0
        Accessible.name: qsTr("Adicionar canal de áudio")
        ToolTip.visible: hovered
        ToolTip.delay: 500
        ToolTip.text: App.audioChannels.canAdd
                      ? qsTr("Adicionar canal: microfone, mesa de som ou interface")
                      : qsTr("Limite de %n canais. Remova um canal para adicionar outro.", "", App.audioChannels.maxChannels)
        onClicked: header.addRequested(addButton)
        contentItem: Item {
            LineIcon {
                anchors.centerIn: parent
                size: 14
                color: Theme.textButton
                path: "M12 5v14M5 12h14"
            }
        }
    }

    Rectangle {
        visible: App.audioChannels.canUndo && undoTimer.running
        implicitWidth: undoRow.implicitWidth + 16
        implicitHeight: 28
        radius: 6
        color: Theme.button
        border.color: Theme.fieldBorder

        RowLayout {
            id: undoRow
            anchors.centerIn: parent
            spacing: 6
            Text {
                text: qsTr("%1 removido").arg(App.audioChannels.removedName)
                color: Theme.textButton
                font.family: Theme.sans
                font.pixelSize: 12
            }
            TButton {
                implicitHeight: 24
                leftPadding: 4
                rightPadding: 4
                textSize: 11
                fill: "transparent"
                stroke: "transparent"
                ink: Theme.accentText
                text: qsTr("Desfazer")
                onClicked: App.audioChannels.undoRemove()
            }
        }
    }
    Timer {
        id: undoTimer
        interval: 8000
        onTriggered: App.audioChannels.dismissUndo()
    }
    Connections {
        target: App.audioChannels
        function onUndoChanged() {
            if (App.audioChannels.canUndo)
                undoTimer.restart()
        }
    }

    Item { Layout.fillWidth: true }

    // M (Master) e os buses ativos, como no mockup ("Buses M · A · B").
    Text {
        text: qsTr("Buses %1").arg(["M"].concat(App.audioSettings.activeBuses.map(bus => bus.letter)).join(" · "))
        color: Theme.textTertiary
        font.family: Theme.sans
        font.pixelSize: 11
        elide: Text.ElideRight
    }
}
