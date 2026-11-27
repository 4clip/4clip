pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Parte rolável do mixer: CANAIS (mesa e microfones, com a faixa "+ Canal" no fim) e INPUTS (uma
// faixa por input com som, com o filtro "Todos ▾"). Rola na horizontal; a sobra de largura é
// repartida até 80 px por canal e 64 px por input. Faixa no ar fora de vista: pílula na borda.
Item {
    id: scroll

    signal channelEditRequested(var strip, string mode)
    signal addRequested(var anchor)
    signal inputSoundRequested(var strip)
    signal propertiesRequested(int inputId)

    readonly property bool scrolling: flick.contentWidth > flick.width + 1
    readonly property int channelCount: Math.max(0, channels.count - 1) // sem o Master (fica à esquerda)
    readonly property int inputCount: inputs.count
    readonly property real spare: Math.max(0, flick.width - groups.naturalWidth)
    readonly property real share: spare / Math.max(1, channelCount + inputCount)
    readonly property real channelWidth: Math.min(80, 64 + share)
    readonly property real inputWidth: Math.min(64, 56 + share)

    function addAnchor() {
        flick.contentX = Math.max(0, flick.contentWidth - flick.width)
        return addStrip
    }

    function flashChannel(row) {
        const added = channels.itemAt(row) as ChannelStrip
        if (!added)
            return
        flick.contentX = Math.max(0, Math.min(added.x - 6, flick.contentWidth - flick.width))
        added.flash()
    }

    // Faixas de input no ar escondidas à esquerda (side < 0) ou à direita (side > 0).
    function hiddenOnAir(side) {
        let count = 0
        for (let i = 0; i < inputs.count; ++i) {
            const item = inputs.itemAt(i) as InputStrip
            const x = item ? item.mapToItem(flick, 0, 0).x : 0
            if (item && item.onAir && (side < 0 ? x + item.width < 0 : x > flick.width))
                ++count
        }
        return count
    }

    Flickable {
        id: flick
        anchors.fill: parent
        contentWidth: groups.width
        contentHeight: height
        flickableDirection: Flickable.HorizontalFlick
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        ScrollBar.horizontal: ScrollBar { policy: scroll.scrolling ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff }

        Row {
            id: groups
            height: flick.height - (scroll.scrolling ? 8 : 0)
            spacing: 0
            // Largura sem a sobra repartida (canais de 64, inputs de 56).
            readonly property real naturalWidth: scroll.channelCount * 70 + 50 + (scroll.inputCount > 0 ? 13 + scroll.inputCount * 62 : 0)

            MixerGroup {
                height: groups.height
                title: qsTr("CANAIS")

                Repeater {
                    id: channels
                    model: App.audio

                    ChannelStrip {
                        id: channelStrip
                        visible: !isMaster
                        width: scroll.channelWidth
                        height: parent.height
                        onEditRequested: mode => scroll.channelEditRequested(channelStrip, mode)
                    }
                }
                AddChannelStrip {
                    id: addStrip
                    height: parent.height
                    alone: scroll.channelCount === 0
                    onClicked: scroll.addRequested(addStrip)
                }
            }

            Rectangle {
                visible: App.inputAudio.stripFilter !== 2 // NoStrips
                width: 13
                height: groups.height
                color: "transparent"
                Rectangle { anchors.centerIn: parent; width: 1; height: parent.height; color: Theme.panelBorder }
            }

            MixerGroup {
                visible: App.inputAudio.stripFilter !== 2
                height: groups.height
                title: qsTr("INPUTS · %1").arg(inputs.count)
                header: InputFilterButton {}

                Repeater {
                    id: inputs
                    model: App.inputAudio.visibleStrips

                    InputStrip {
                        id: inputStrip
                        width: scroll.inputWidth
                        height: parent.height
                        onSoundRequested: scroll.inputSoundRequested(inputStrip)
                        onPropertiesRequested: scroll.propertiesRequested(inputStrip.inputId)
                    }
                }
            }
        }
    }

    EdgePill { anchors.left: parent.left; side: -1 }
    EdgePill { anchors.right: parent.right; side: 1 }

    // "‹ 2 no ar" / "1 no ar ›": faixa de input no ar fora de vista. Clique rola até ela.
    component EdgePill: TButton {
        property int side: 1
        readonly property int hidden: flick.contentX >= 0 && flick.width > 0 ? scroll.hiddenOnAir(side) : 0

        anchors.bottom: parent.bottom
        anchors.bottomMargin: 40
        visible: hidden > 0
        implicitHeight: 18
        leftPadding: 6
        rightPadding: 6
        textSize: 10
        fill: Theme.programLabel
        stroke: Theme.programLabel
        ink: Theme.textOnStrong
        text: side < 0 ? qsTr("‹ %1 no ar").arg(hidden) : qsTr("%1 no ar ›").arg(hidden)
        onClicked: flick.contentX = side < 0 ? 0 : Math.max(0, flick.contentWidth - flick.width)
    }
}
