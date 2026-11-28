pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Programação: o roteiro do evento numa faixa horizontal de itens, em blocos com horário.
// Com o mouse: clique manda ao preview, duplo clique leva ao ar, arrastar reordena (o bloco
// inteiro pela alça), soltar sobre outro item agrupa, Cmd/Ctrl e Shift selecionam vários para
// agrupar e desagrupar. O lápis (ou o botão direito) abre a janela do item ou do bloco:
// horários, tempo no ar e overlays.
// As regras moram no App.rundown (RundownController); aqui só desenho e repasse.
Item {
    id: root

    property int draggedItemId: 0
    property int draggedItemIndex: -1
    property int draggedItemBlock: 0
    property int draggedBlockId: 0

    readonly property int fullWidth: 150
    readonly property int compactWidth: 30
    readonly property int itemOverhead: 12
    readonly property int addTileWidth: 96
    // Mesma altura do cartão do RundownItem (título + miniatura 16:9).
    readonly property int cardHeight: 31 + Math.round((fullWidth - 6) * 9 / 16)

    function beginDrag(itemId: int, index: int, blockId: int, label: string) {
        ghost.label = label
        draggedItemIndex = index
        draggedItemBlock = blockId
        draggedItemId = itemId
    }

    function beginBlockDrag(blockId: int, label: string) {
        ghost.label = label
        draggedBlockId = blockId
    }

    function endDrag() {
        ghost.Drag.drop()
        draggedItemId = 0
        draggedBlockId = 0
    }

    readonly property bool dragging: draggedItemId !== 0 || draggedBlockId !== 0

    // Quantos itens cabem inteiros; os outros ficam compactos (o modelo escolhe quais).
    Binding {
        target: App.rundown.items
        property: "fullCapacity"
        value: Math.max(1, Math.floor((strip.width - root.addTileWidth - App.rundown.count * (root.compactWidth + root.itemOverhead))
                                      / (root.fullWidth - root.compactWidth)))
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: qsTr("Programação")
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }
            Text {
                text: (App.rundown.count === 1 ? qsTr("1 item · início") : qsTr("%1 itens · início").arg(App.rundown.count))
                color: Theme.textTertiary
                font.family: Theme.sans
                font.pixelSize: 12
            }
            RundownInlineEdit {
                Layout.preferredWidth: implicitWidth
                text: App.rundown.startTime
                mono: true
                color: Theme.textSecondary
                accessibleName: qsTr("Hora de início da programação")
                // Hora: só números e ":" ("19:30" ou "1930").
                maximumLength: 5
                validator: RegularExpressionValidator { regularExpression: /^(\d{0,4}|\d{1,2}:\d{0,2})$/ }
                onCommitted: value => App.rundown.setStartTime(value)
            }
            Text {
                Layout.fillWidth: true
                Layout.leftMargin: 8
                text: qsTr("Arraste para reordenar (o bloco pela alça) · solte sobre outro item para agrupar · o lápis edita horários, tempo no ar e overlays · %1-clique seleciona vários")
                          .arg(Qt.platform.os === "osx" ? "Cmd" : "Ctrl")
                color: Theme.textTertiary
                font.family: Theme.sans
                font.pixelSize: 11
                elide: Text.ElideRight
            }

            component HeaderButton: TButton {
                implicitHeight: 28
                textSize: 12
                leftPadding: 10
                rightPadding: 10
            }

            HeaderButton {
                text: qsTr("Agrupar")
                enabled: App.rundown.selectedCount > 0
                onClicked: App.rundown.groupSelected()
            }
            HeaderButton {
                text: qsTr("Desagrupar")
                enabled: App.rundown.canUngroup
                onClicked: App.rundown.ungroupSelected()
            }
            HeaderButton {
                text: qsTr("Próximo")
                enabled: App.rundown.count > 0
                Accessible.name: qsTr("Levar o próximo item ao ar")
                onClicked: App.rundown.takeNext()
            }
            HeaderButton {
                id: addButton
                text: qsTr("+ Adicionar")
                onClicked: addMenu.openBelow(addButton)
            }
        }

        // Item que não foi ao ar porque o plugin recusou o pedido (hino fora deste computador).
        RowLayout {
            Layout.fillWidth: true
            visible: App.rundown.problem.length > 0
            spacing: 8

            // Quebra a linha: a parte que diz o que fazer não pode sumir no corte.
            Text {
                Layout.fillWidth: true
                text: App.rundown.problem
                color: Theme.warningText
                font.family: Theme.sans
                font.pixelSize: 12
                wrapMode: Text.WordWrap
                maximumLineCount: 3
                elide: Text.ElideRight
            }
            TButton {
                implicitWidth: 22
                implicitHeight: 22
                leftPadding: 0
                rightPadding: 0
                textSize: 12
                text: "×"
                Accessible.name: qsTr("Fechar aviso")
                onClicked: App.rundown.dismissProblem()
            }
        }

        Flickable {
            id: strip
            Layout.fillWidth: true
            Layout.fillHeight: true
            // Pelo menos a largura visível: o clique no vazio à direita também limpa a seleção.
            contentWidth: Math.max(itemsRow.width, width)
            contentHeight: height
            flickableDirection: Flickable.HorizontalFlick
            boundsBehavior: Flickable.StopAtBounds
            interactive: !root.dragging
            clip: true
            ScrollBar.horizontal: ScrollBar {}

            // Clique fora dos itens limpa a seleção.
            TapHandler {
                onTapped: point => {
                    // A posição já é do conteúdo (onde a fileira está em 0,0): somar contentX
                    // apontava para depois do cartão clicado e limpava a seleção.
                    if (!itemsRow.childAt(point.position.x, point.position.y))
                        App.rundown.clearSelection()
                }
            }

            Row {
                id: itemsRow

                Repeater {
                    model: App.rundown.items
                    delegate: RundownItem {
                        id: rundownItem
                        draggedItemId: root.draggedItemId
                        draggedItemIndex: root.draggedItemIndex
                        draggedItemBlock: root.draggedItemBlock
                        draggedBlockId: root.draggedBlockId
                        onDragStarted: itemId => root.beginDrag(itemId, rundownItem.index, rundownItem.blockId,
                                                                rundownItem.cue.length > 0 ? rundownItem.cue : rundownItem.name)
                        onBlockDragStarted: blockId => root.beginBlockDrag(blockId, rundownItem.blockName)
                        onDragMoved: scenePoint => ghost.follow(scenePoint)
                        onDragFinished: root.endDrag()
                        onEditRequested: itemId => itemEditor.openFor(itemId)
                        onBlockEditRequested: blockId => blockEditor.openFor(blockId)
                    }
                }

                // Fim da programação: soltar aqui leva o item para o fim, fora de bloco.
                DropArea {
                    width: 24
                    height: strip.height
                    keys: ["fourclip/rundown-item"]
                    enabled: root.dragging
                    onDropped: root.draggedBlockId !== 0 ? App.rundown.moveBlock(root.draggedBlockId, App.rundown.count)
                                                         : App.rundown.move(root.draggedItemId, App.rundown.count, 0)

                    Rectangle {
                        visible: parent.containsDrag
                        x: 6
                        y: 26
                        width: 3
                        height: root.cardHeight
                        radius: 1.5
                        color: Theme.accent
                    }
                }

                AddTile {
                    id: addTile
                    width: root.addTileWidth
                    height: root.cardHeight
                    y: 26
                }
            }
        }
    }

    Text {
        visible: App.rundown.count === 0
        anchors.centerIn: parent
        width: Math.min(parent.width - 40, 520)
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
        text: qsTr("Monte o roteiro do evento: clique em Adicionar e escolha os inputs na ordem em que vão ao ar.")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 13
    }

    RundownItemEditor { id: itemEditor }
    RundownBlockEditor { id: blockEditor }

    RundownAddMenu {
        id: addMenu

        // Alinha pela direita do botão (o "+ Adicionar" do cabeçalho); sem espaço à esquerda
        // (o "Adicionar" da faixa vazia), pela esquerda. As margens mantêm o menu na janela.
        function openBelow(anchorItem: Item) {
            parent = anchorItem
            const rightAligned = anchorItem.width - width
            x = anchorItem.mapToItem(null, rightAligned, 0).x < margins ? 0 : rightAligned
            y = anchorItem.height + 4
            open()
        }
    }

    component AddTile: Rectangle {
        id: tile
        radius: 7
        color: "transparent"
        border.color: tileHover.hovered ? Theme.accent : Theme.fieldBorder
        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Adicionar item à programação")

        HoverHandler { id: tileHover; cursorShape: Qt.PointingHandCursor }
        TapHandler { onTapped: addMenu.openBelow(tile) }

        Column {
            anchors.centerIn: parent
            spacing: 2
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "+"
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 20
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Adicionar")
                color: Theme.textButton
                font.family: Theme.sans
                font.pixelSize: 11
                font.weight: Font.DemiBold
            }
        }
    }

    RundownDragGhost {
        id: ghost
        active: root.dragging
    }
}
