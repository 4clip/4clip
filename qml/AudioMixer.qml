pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Mixer de áudio à direita dos monitores: Master fixo à esquerda e, rolando, os CANAIS (mesa e
// microfones; "+ Canal" no fim) e os INPUTS com som. O nome de cada faixa abre o popover dela.
// Remover canal deixa "Desfazer" no cabeçalho, que também conta o que está no ar.
Rectangle {
    id: root

    signal propertiesRequested(int inputId)

    radius: Theme.radiusCard
    color: Theme.panel
    border.color: Theme.panelBorder

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        MixerHeader {
            Layout.fillWidth: true
            showAdd: scroll.scrolling
            onAddRequested: popover.openNew(scroll.addAnchor())
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            MixerMaster {
                Layout.fillHeight: true
                Layout.preferredWidth: 64
            }
            Rectangle {
                Layout.fillHeight: true
                Layout.leftMargin: 6
                Layout.rightMargin: 6
                implicitWidth: 1
                color: Theme.panelBorder
            }
            MixerScroll {
                id: scroll
                Layout.fillWidth: true
                Layout.fillHeight: true
                onChannelEditRequested: (strip, mode) => popover.openEdit(strip, mode)
                onAddRequested: anchor => popover.openNew(anchor)
                onInputSoundRequested: strip => soundPopover.openFor(strip)
                onPropertiesRequested: inputId => root.propertiesRequested(inputId)
            }
        }
    }

    AudioChannelPopover {
        id: popover
        // Canal novo: o mixer rola até ele e a borda pisca.
        onAdded: row => Qt.callLater(() => scroll.flashChannel(row))
    }

    InputSoundPopover {
        id: soundPopover
        onPropertiesRequested: inputId => root.propertiesRequested(inputId)
    }
}
