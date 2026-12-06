pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic

// Grade de cartões de inputs da aba atual, com o cartão de adicionar no fim.
//
// Mouse: clique manda ao preview (e desfaz a seleção), duplo clique leva ao ar, Cmd/Shift-clique
// só seleciona, Esc limpa a seleção. Arrastar a miniatura leva o cartão — ou a seleção inteira,
// se ele faz parte dela — para outra posição da grade (uma linha mostra onde cai) ou para uma
// aba da barra de abas (GroupTabs). Numa aba filtrada, a posição vale entre os cartões visíveis;
// a conta na grade completa é do InputSelection/GridReorder.
//
// Arquivos arrastados do Finder/Explorer (FileDropArea) viram inputs na aba aberta, na posição
// em que caíram; o tipo de cada um e o que fica de fora são do App.fileDrop.
Flickable {
    id: scroller

    signal addInputRequested(string group)
    signal propertiesRequested(int inputId)

    // Rótulo da aba atual, para o cartão de adicionar ("na aba Louvor").
    function currentGroupLabel() {
        const options = App.groups.options
        for (let i = 0; i < options.length; ++i) {
            if (options[i].id === App.currentUserGroup)
                return options[i].name
        }
        return qsTr("Todos")
    }

    // Ids sendo arrastados (vazio fora do arraste) e onde cairiam entre os cartões visíveis.
    property list<int> draggedIds: []
    property int dropIndex: -1
    readonly property string dragKey: "fourclip/inputs"

    function beginDrag(inputId: int) {
        draggedIds = selection.dragged(inputId)
        dropIndex = -1
    }

    function endDrag() {
        if (ghost.Drag.active)
            ghost.Drag.drop()
        draggedIds = []
        dropIndex = -1
    }

    function reorderDragged() {
        moveTo(draggedIds, dropIndex)
    }

    function moveTo(ids: list<int>, index: int) {
        const steps = selection.reorderSteps(ids, index)
        for (const step of steps)
            App.inputLibrary.reorder(step.inputId, step.position)
    }

    // Soltar no fim da grade (ou fora dos cartões) deixa os inputs novos onde o C++ os pôs: no fim.
    function addDroppedFiles(urls: list<url>, index: int) {
        const cardsBefore = cards.count
        const ids = App.fileDrop.addFiles(urls, App.currentUserGroup)
        if (ids.length > 0 && index >= 0 && index < cardsBefore)
            moveTo(ids, index)
    }

    // Antes de qual cartão visível o ponto (x, y) da grade cai; depois do último = cards.count.
    function dropIndexAt(x: real, y: real): int {
        for (let i = 0; i < cards.count; ++i) {
            const card = cards.itemAt(i)
            if (y < card.y + card.height + spacing && x < card.x + card.width + spacing)
                return x < card.x + card.width / 2 ? i : i + 1
        }
        return cards.count
    }

    InputSelection {
        id: selection
        inputs: App.inputs
        visible: App.visibleInputs
    }

    Shortcut {
        sequence: "Esc"
        enabled: selection.count > 0
        onActivated: selection.clear()
    }

    // Arrastar com o mouse é dos cartões; a roda e o trackpad continuam rolando a grade.
    acceptedButtons: Qt.NoButton
    contentWidth: width
    contentHeight: grid.implicitHeight
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar {}

    readonly property int spacing: 8
    // Largura mínima do cartão: cabe a linha de botões do rodapé (1–3, opções, som e Cut, ~172 px).
    // Com 3 colunas forçadas, numa janela estreita (Windows a 125%) os botões passavam da borda.
    readonly property int minCardWidth: 180
    readonly property int columns: Math.max(1, Math.floor((width + spacing) / (minCardWidth + spacing)))
    readonly property real cardWidth: Math.floor((width - spacing * (columns - 1)) / columns)
    // Miniatura 16:9 pela largura. Numa grade baixa (notebook de 768 px, divisão puxada para
    // baixo) o cartão cabe na altura visível: some a linha do detalhe e a miniatura encolhe até
    // Theme.inputCardMinThumb (o vídeo ganha faixas dos lados). Os botões ficam sempre à vista.
    readonly property real roomyThumb: Math.round((cardWidth - 4) * 9 / 16)
    readonly property bool compact: height < 2 + roomyThumb + Theme.inputCardFooter
    readonly property int footerHeight: compact ? Theme.inputCardFooterCompact : Theme.inputCardFooter
    readonly property real thumbHeight: compact ? Math.max(Theme.inputCardMinThumb, Math.min(roomyThumb, height - 2 - footerHeight))
                                                : roomyThumb
    // Todos com a mesma altura: o minimizado só fica estreito (alvo de clique de 36 px).
    readonly property real cardHeight: 2 + thumbHeight + footerHeight
    readonly property int minimizedWidth: 36

    // Cartão minimizado sob o mouse (InputCard.peeking) e o detalhe dele ao lado.
    function peekAt(card: InputCard, peeking: bool) {
        if (peeking) {
            peekHide.stop()
            peek.card = card
        } else if (peek.card === card) {
            peekHide.restart()
        }
    }

    // À direita do cartão; sem espaço, à esquerda; e sempre dentro do trecho visível da grade.
    function peekX(card: InputCard): real {
        const right = card.x + card.width + spacing
        if (right + peek.width <= width)
            return right
        return Math.max(0, Math.min(card.x - spacing - peek.width, width - peek.width))
    }

    function peekY(card: InputCard): real {
        const top = contentY + spacing
        const bottom = contentY + height - peek.height - spacing
        return Math.max(top, Math.min(card.y, bottom))
    }

    Flow {
        id: grid
        width: scroller.width
        spacing: scroller.spacing

        Repeater {
            id: cards
            model: App.visibleInputs
            delegate: InputCard {
                id: inputCard
                width: minimized ? scroller.minimizedWidth : scroller.cardWidth
                height: scroller.cardHeight
                thumbHeight: scroller.thumbHeight
                compact: scroller.compact
                selected: selection.ids.includes(inputId)
                opacity: scroller.draggedIds.includes(inputId) ? 0.5 : 1
                onPropertiesRequested: id => scroller.propertiesRequested(id)
                onMinimizeRequested: id => App.inputLibrary.toggleMinimized(id)
                onPeekingChanged: scroller.peekAt(inputCard, peeking)
                onClicked: id => selection.setAnchor(id)
                onToggleRequested: id => selection.toggle(id)
                onExtendRequested: id => selection.extendTo(id)
                onDragStarted: id => scroller.beginDrag(id)
                onDragMoved: point => ghost.follow(point)
                onDragFinished: scroller.endDrag()
            }
        }

        // Cartão de adicionar input: abre o diálogo já na aba atual.
        Rectangle {
            id: addCard
            width: scroller.cardWidth
            height: scroller.cardHeight
            radius: Theme.radiusCard
            color: "transparent"
            border.color: addHover.hovered ? Theme.accent : Theme.fieldBorder

            HoverHandler { id: addHover; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: scroller.addInputRequested(App.currentUserGroup) }
            Accessible.role: Accessible.Button
            Accessible.name: qsTr("Adicionar input")

            Column {
                anchors.centerIn: parent
                spacing: 4
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "+"
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 22
                }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: qsTr("Adicionar input")
                    color: Theme.textButton
                    font.family: Theme.sans
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: qsTr("na aba %1").arg(scroller.currentGroupLabel())
                    color: Theme.textTertiary
                    font.family: Theme.sans
                    font.pixelSize: 11
                }
            }
        }
    }

    InputCardPeek {
        id: peek
        x: card ? scroller.peekX(card) : 0
        y: card ? scroller.peekY(card) : 0
        onHoveredChanged: hovered ? peekHide.stop() : peekHide.restart()
        onPropertiesRequested: id => {
            peek.card = null
            scroller.propertiesRequested(id)
        }
        // O cartão saiu da grade (outra aba, removido, restaurado): o detalhe some junto.
        Connections {
            target: peek.card
            function onMinimizedChanged() { if (!peek.card.minimized) peek.card = null }
        }
    }

    // Do cartão para o detalhe o mouse atravessa o vão entre os dois: um instante de folga.
    Timer {
        id: peekHide
        interval: 200
        onTriggered: if (!peek.hovered) peek.card = null
    }

    // Reordenar: a grade inteira recebe o arraste e calcula a posição pelo ponteiro.
    DropArea {
        anchors.fill: grid
        keys: [scroller.dragKey]
        onEntered: drag => scroller.dropIndex = scroller.dropIndexAt(drag.x, drag.y)
        onPositionChanged: drag => scroller.dropIndex = scroller.dropIndexAt(drag.x, drag.y)
        onExited: scroller.dropIndex = -1
        // A posição é recalculada no próprio soltar (não confia no último movimento).
        onDropped: drop => {
            scroller.dropIndex = scroller.dropIndexAt(drop.x, drop.y)
            if (scroller.dropIndex < 0 || scroller.draggedIds.length === 0)
                return
            scroller.reorderDragged()
            drop.accept(Qt.MoveAction)
        }
    }

    DropIndicator {
        index: scroller.dropIndex
        active: scroller.draggedIds.length > 0
        cardHeight: addCard.height
    }

    // Arquivos de fora: a área cobre a grade e o espaço vazio abaixo dela.
    FileDropArea {
        id: fileDrop
        width: scroller.width
        height: Math.max(grid.height, scroller.height)
        viewY: scroller.contentY
        viewHeight: scroller.height
        property int index: -1
        onMoved: (x, y) => index = scroller.dropIndexAt(x, y)
        onExited: index = -1
        onFilesDropped: (urls, x, y) => {
            scroller.addDroppedFiles(urls, scroller.dropIndexAt(x, y))
            index = -1
        }
    }

    DropIndicator {
        index: fileDrop.index
        active: fileDrop.active && fileDrop.acceptedCount > 0
        cardHeight: addCard.height
    }

    DragGhost {
        id: ghost
        ids: scroller.draggedIds
        keys: [scroller.dragKey].concat(scroller.draggedIds.map(id => "fourclip/input/" + id))
    }

    // Linha vertical entre dois cartões, onde o arraste vai cair.
    component DropIndicator: Rectangle {
        id: indicator

        property int index: -1
        property bool active: false
        property real cardHeight: 0
        readonly property Item before: index >= 0 && index < cards.count ? cards.itemAt(index) : null
        readonly property Item after: index > 0 && index <= cards.count ? cards.itemAt(index - 1) : null

        visible: active && (before !== null || after !== null)
        width: 3
        height: cardHeight
        radius: 1.5
        color: Theme.accent
        x: before ? before.x - (scroller.spacing + width) / 2 : (after ? after.x + after.width + (scroller.spacing - width) / 2 : 0)
        y: before ? before.y : (after ? after.y : 0)
    }

    // Etiqueta que segue o ponteiro durante o arraste, por cima de tudo (passa sobre as abas).
    component DragGhost: Rectangle {
        id: dragGhost

        property list<int> ids: []
        property list<string> keys: []

        function follow(scenePoint: point) {
            x = scenePoint.x - width / 2
            y = scenePoint.y - height / 2
        }

        parent: Overlay.overlay
        visible: ids.length > 0
        width: label.implicitWidth + 20
        height: 28
        radius: Theme.radiusControl
        color: Theme.selected
        border.color: Theme.accent
        Drag.active: visible
        Drag.keys: keys
        Drag.hotSpot.x: width / 2
        Drag.hotSpot.y: height / 2

        Text {
            id: label
            anchors.centerIn: parent
            text: dragGhost.ids.length === 1 ? App.inputs.label(dragGhost.ids[0]) : qsTr("%1 inputs").arg(dragGhost.ids.length)
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 12
            font.weight: Font.DemiBold
        }
    }

    // Só as colunas e a altura visível que os cartões ocupam (com o de adicionar): o recorte do
    // tour fica justo nos cartões e o cartão do passo cabe ao lado, como no mockup.
    Item {
        id: usedArea
        readonly property int usedColumns: Math.min(cards.count + 1, scroller.columns)
        y: scroller.contentY
        width: usedColumns * (scroller.cardWidth + scroller.spacing) - scroller.spacing
        height: Math.max(0, Math.min(grid.height - scroller.contentY, scroller.height))
    }
    TourTarget { name: "inputGrid"; item: usedArea }
    // Passo do título: só o cartão de adicionar, que abre o diálogo já no tipo Título.
    TourTarget { name: "addCard"; item: addCard }

    Text {
        visible: cards.count === 0 && App.searchText.length > 0
        anchors.top: grid.bottom
        anchors.topMargin: 12
        text: qsTr("Nenhum input encontrado para “%1”.").arg(App.searchText)
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
    }
}
