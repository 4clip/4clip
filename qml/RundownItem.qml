pragma ComponentBehavior: Bound

import QtQuick

// Um item da programação na faixa horizontal: o pedaço da moldura do bloco (o primeiro
// pedaço leva alça, nome e horário; o último o "avançar sozinho"), o cartão e as áreas de soltar.
// Item arrastado: na borda esquerda entra antes deste item (no bloco dele, se dentro da
// moldura); na sobra à esquerda da moldura entra antes, fora do bloco; no meio agrupa com este
// ou, no mesmo bloco, passa para o outro lado dele (trocar a ordem).
// Bloco arrastado (pela alça): só entre blocos e itens soltos, nunca no meio de outro bloco.
Item {
    id: item

    required property int index
    required property int itemId
    required property int inputId
    required property int number
    required property string name
    required property int kind
    required property string cue
    required property string duration
    required property bool hasMedia
    required property int blockId
    required property string blockName
    required property string blockTime
    required property string blockFixedTime
    required property bool blockLate
    required property bool blockAutoAdvance
    required property bool blockFirst
    required property bool blockLast
    required property int blockSize
    required property int blockFullCount
    required property bool compact
    required property bool onAir
    required property bool inPreview
    required property bool isNext
    required property bool selected
    required property string fixedTime
    required property bool late
    required property string airLimit
    required property int overlayCount
    required property string blockEndTime
    required property bool blockOverrun

    // O que está sendo arrastado (0: nada), vindo do painel: um item (e de onde ele veio) ou
    // um bloco inteiro.
    property int draggedItemId: 0
    property int draggedItemIndex: -1
    property int draggedItemBlock: 0
    property int draggedBlockId: 0

    signal dragStarted(int itemId)
    signal blockDragStarted(int blockId)
    signal dragMoved(point scenePoint)
    signal dragFinished()
    signal editRequested(int itemId)
    signal blockEditRequested(int blockId)

    readonly property int fullWidth: 150
    readonly property int compactWidth: 30
    readonly property int bandHeight: 26
    readonly property int innerSpacing: 4
    readonly property int framePad: 4
    readonly property int segmentGap: 8
    readonly property int zoneWidth: compact ? 8 : 16

    readonly property bool inBlock: blockId !== 0
    readonly property bool startsSegment: !inBlock || blockFirst
    readonly property int gap: startsSegment ? segmentGap : 0
    readonly property int leftPad: inBlock && blockFirst ? framePad : 0
    readonly property int rightPad: !inBlock ? 0 : (blockLast ? framePad : innerSpacing)
    readonly property int cardWidth: compact ? compactWidth : fullWidth
    // Largura da moldura inteira do bloco, para o nome caber no primeiro pedaço.
    readonly property real blockSpan: blockFullCount * fullWidth + (blockSize - blockFullCount) * compactWidth
                                      + (blockSize - 1) * innerSpacing + 2 * framePad
    readonly property bool dragging: draggedItemId !== 0
    readonly property bool draggingBlock: draggedBlockId !== 0
    // Item do mesmo bloco solto no meio deste: troca de lado com ele (sem agrupar).
    readonly property bool swapTarget: centerZone.containsDrag && inBlock && draggedItemBlock === blockId
    // Título + miniatura 16:9 da largura inteira; o compacto tem a mesma altura.
    readonly property int cardHeight: 31 + Math.round((fullWidth - 6) * 9 / 16)

    width: gap + leftPad + cardWidth + rightPad
    implicitHeight: bandHeight + cardHeight + framePad
    z: blockFirst ? 1 : 0

    // Moldura do bloco: cada pedaço desenha a sua parte; só as pontas são arredondadas.
    Item {
        visible: item.inBlock
        x: item.gap
        width: item.width - item.gap
        height: item.height
        clip: true

        Rectangle {
            readonly property int overhang: radius + 2
            x: item.blockFirst ? 0 : -overhang
            width: parent.width + (item.blockFirst ? 0 : overhang) + (item.blockLast ? 0 : overhang)
            height: parent.height
            radius: Theme.radiusCard
            color: Theme.selected
            border.color: Theme.accent
        }
    }

    RundownBlockHeader {
        visible: item.inBlock && item.blockFirst
        x: item.gap + 6
        y: 0
        width: Math.max(0, item.blockSpan - 14 - 40) // 40: o interruptor no último pedaço
        height: item.bandHeight
        blockId: item.blockId
        name: item.blockName
        time: item.blockTime
        fixedTime: item.blockFixedTime
        endTime: item.blockEndTime
        late: item.blockLate
        overrun: item.blockOverrun
        onEditRequested: item.blockEditRequested(item.blockId)
        onGripDragStarted: item.blockDragStarted(item.blockId)
        onGripDragMoved: scenePoint => item.dragMoved(scenePoint)
        onGripDragFinished: item.dragFinished()
    }

    RundownToggle {
        id: autoAdvance
        visible: item.inBlock && item.blockLast
        anchors.right: parent.right
        anchors.rightMargin: 8
        y: (item.bandHeight - height) / 2
        checked: item.blockAutoAdvance
        Accessible.name: qsTr("Avançar sozinho no bloco %1").arg(item.blockName)
        onToggled: App.rundown.setBlockAutoAdvance(item.blockId, autoAdvance.checked)
    }

    RundownCard {
        id: card
        x: item.gap + item.leftPad
        y: item.bandHeight
        width: item.cardWidth
        height: item.cardHeight
        itemId: item.itemId
        inputId: item.inputId
        number: item.number
        name: item.name
        kind: item.kind
        cue: item.cue
        duration: item.duration
        hasMedia: item.hasMedia
        compact: item.compact
        onAir: item.onAir
        inPreview: item.inPreview
        isNext: item.isNext
        selected: item.selected
        fixedTime: item.fixedTime
        late: item.late
        airLimit: item.airLimit
        overlayCount: item.overlayCount
        opacity: item.draggedItemId === item.itemId || (item.inBlock && item.draggedBlockId === item.blockId) ? 0.45 : 1
        groupTarget: centerZone.containsDrag && !item.swapTarget
        onEditRequested: item.editRequested(item.itemId)

        DragHandler {
            target: null
            onActiveChanged: active ? item.dragStarted(item.itemId) : item.dragFinished()
            onCentroidChanged: if (active) item.dragMoved(centroid.scenePosition)
        }
    }

    // --- Áreas de soltar ---------------------------------------------------------------

    component Zone: DropArea {
        property bool showLine: true
        // Vale para soltar um bloco inteiro aqui.
        property bool takesBlocks: false
        y: item.bandHeight
        height: item.height - item.bandHeight
        keys: ["fourclip/rundown-item"]
        enabled: item.dragging || (item.draggingBlock && takesBlocks)

        Rectangle {
            visible: parent.showLine && parent.containsDrag
            anchors.horizontalCenter: parent.left
            width: 3
            height: parent.height
            radius: 1.5
            color: Theme.accent
        }
    }

    function dropBefore(blockId: int) {
        if (item.draggingBlock)
            App.rundown.moveBlock(item.draggedBlockId, item.index)
        else
            App.rundown.move(item.draggedItemId, item.index, blockId)
    }

    Zone {
        // Sobra antes da moldura: fora do bloco.
        x: 0
        width: item.gap
        visible: item.gap > 0
        takesBlocks: true
        onDropped: item.dropBefore(0)
    }
    Zone {
        x: item.gap
        width: item.leftPad + item.zoneWidth
        takesBlocks: item.startsSegment
        onDropped: item.dropBefore(item.blockId)
    }
    Zone {
        // Fim do bloco, por dentro da moldura.
        visible: item.inBlock && item.blockLast
        x: item.width - item.framePad - item.zoneWidth
        width: item.zoneWidth + item.framePad
        showLine: false
        takesBlocks: true
        onDropped: item.draggingBlock ? App.rundown.moveBlock(item.draggedBlockId, item.index + 1)
                                      : App.rundown.move(item.draggedItemId, item.index + 1, item.blockId)

        Rectangle {
            visible: parent.containsDrag
            anchors.horizontalCenter: parent.right
            anchors.horizontalCenterOffset: -item.framePad / 2
            width: 3
            height: parent.height
            radius: 1.5
            color: Theme.accent
        }
    }
    Zone {
        id: centerZone
        x: card.x + item.zoneWidth
        width: Math.max(0, card.width - 2 * item.zoneWidth)
        showLine: false
        enabled: item.dragging && item.draggedItemId !== item.itemId
        onDropped: App.rundown.dropOn(item.draggedItemId, item.itemId)

        // Mesmo bloco: a linha mostra de que lado do cartão o item vai ficar.
        Rectangle {
            visible: item.swapTarget
            x: item.draggedItemIndex < item.index ? parent.width + item.zoneWidth - 1.5 : -item.zoneWidth - 1.5
            width: 3
            height: parent.height
            radius: 1.5
            color: Theme.accent
        }
    }
}
