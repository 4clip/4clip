pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Programação: o roteiro do evento numa faixa horizontal de itens, em blocos com horário.
// Com o mouse: clique manda ao preview, duplo clique leva ao ar, arrastar reordena, soltar
// sobre outro item agrupa, Cmd/Ctrl e Shift selecionam vários para agrupar e desagrupar.
// As regras moram no App.rundown (RundownController); aqui só desenho e repasse.
Item {
    id: root

    property int draggedItemId: 0

    readonly property int fullWidth: 150
    readonly property int compactWidth: 30
    readonly property int itemOverhead: 12
    readonly property int addTileWidth: 96
    // Mesma altura do cartão do RundownItem (título + miniatura 16:9).
    readonly property int cardHeight: 31 + Math.round((fullWidth - 6) * 9 / 16)

    function beginDrag(itemId: int, label: string) {
        ghost.label = label
        draggedItemId = itemId
    }

    function endDrag() {
        ghost.Drag.drop()
        draggedItemId = 0
    }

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
                onCommitted: value => App.rundown.setStartTime(value)
            }
            Text {
                Layout.fillWidth: true
                Layout.leftMargin: 8
                text: qsTr("Arraste para reordenar · solte sobre outro item para agrupar · %1-clique seleciona vários")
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
            interactive: root.draggedItemId === 0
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
                        onDragStarted: itemId => root.beginDrag(itemId, rundownItem.cue.length > 0 ? rundownItem.cue : rundownItem.name)
                        onDragMoved: scenePoint => ghost.follow(scenePoint)
                        onDragFinished: root.endDrag()
                    }
                }

                // Fim da programação: soltar aqui leva o item para o fim, fora de bloco.
                DropArea {
                    width: 24
                    height: strip.height
                    keys: ["fourclip/rundown-item"]
                    enabled: root.draggedItemId !== 0
                    onDropped: App.rundown.move(root.draggedItemId, App.rundown.count, 0)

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

    RundownAddMenu {
        id: addMenu

        function openBelow(anchorItem: Item) {
            parent = anchorItem
            x = anchorItem.width - width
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

    // Etiqueta que segue o ponteiro durante o arraste, por cima de tudo.
    Rectangle {
        id: ghost

        property string label

        function follow(scenePoint: point) {
            x = scenePoint.x - width / 2
            y = scenePoint.y - height / 2
        }

        parent: Overlay.overlay
        visible: root.draggedItemId !== 0
        width: ghostText.implicitWidth + 20
        height: 28
        radius: Theme.radiusControl
        color: Theme.selected
        border.color: Theme.accent
        Drag.active: visible
        Drag.keys: ["fourclip/rundown-item"]
        Drag.hotSpot.x: width / 2
        Drag.hotSpot.y: height / 2

        Text {
            id: ghostText
            anchors.centerIn: parent
            text: ghost.label
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 12
            font.weight: Font.DemiBold
        }
    }
}
