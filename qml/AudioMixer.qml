pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Mixer de áudio à direita dos monitores. Rola na horizontal se houver muitos canais. A faixa
// "+ Canal" no fim (e o "+" no cabeçalho quando há rolagem) abre o popover do canal novo; o nome
// de cada faixa abre o mesmo popover para editar. Remover deixa "Desfazer" no cabeçalho.
Rectangle {
    id: root

    radius: Theme.radiusCard
    color: Theme.panel
    border.color: Theme.panelBorder

    readonly property bool scrolling: channels.contentWidth > channels.width + 1

    function openNew() {
        channels.positionViewAtEnd()
        popover.openNew(channels.footerItem)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 10

        MixerHeader {
            Layout.fillWidth: true
            showAdd: root.scrolling
            onAddRequested: root.openNew()
        }

        ListView {
            id: channels
            Layout.fillWidth: true
            Layout.fillHeight: true
            orientation: ListView.Horizontal
            spacing: 6
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: App.audio

            readonly property bool alone: count === 1
            readonly property real addWidth: (alone ? 64 : 44) + spacing
            // Divide a largura (menos a faixa "+ Canal") entre os canais; abaixo de 64 px, rola.
            readonly property real stripWidth: Math.max(64, (width - addWidth - spacing * (count - 1)) / Math.max(1, count))

            delegate: ChannelStrip {
                id: stripItem
                width: channels.stripWidth
                height: channels.height
                onEditRequested: mode => popover.openEdit(stripItem, mode)
            }

            footer: Item {
                width: channels.addWidth
                height: channels.height

                AddChannelStrip {
                    id: addStrip
                    anchors.right: parent.right
                    width: parent.width - channels.spacing
                    height: parent.height
                    alone: channels.alone
                    onClicked: popover.openNew(addStrip)
                }
            }

            ScrollBar.horizontal: ScrollBar {
                policy: root.scrolling ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff
            }
        }
    }

    AudioChannelPopover {
        id: popover
        // Canal novo: o mixer rola até ele e a borda pisca.
        onAdded: row => {
            channels.positionViewAtIndex(row, ListView.Contain)
            Qt.callLater(() => {
                const added = channels.itemAtIndex(row) as ChannelStrip
                if (added)
                    added.flash()
            })
        }
    }
}
