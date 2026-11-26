pragma ComponentBehavior: Bound

import QtQuick

// Cartão de um item da programação. Inteiro: número, nome, ícone do tipo (o × de tirar no
// lugar dele com o mouse em cima), miniatura, selo e duração.
// Item com pedido de plugin (hino da fila): o título é o rótulo do pedido no lugar do nome.
// Compacto (pouco espaço): número e nome na vertical. Clique manda ao preview, duplo clique
// leva ao ar (como na grade); Cmd/Ctrl e Shift só selecionam.
Rectangle {
    id: card

    property int itemId: 0
    property int inputId: -1
    property int number: 0
    property string name
    property int kind: -1 // InputKind do input
    // Rótulo do pedido ao plugin ("Hino 15 · Castelo forte"); vazio no item comum.
    property string cue
    property string duration
    property bool hasMedia: false
    property bool compact: false
    property bool onAir: false
    property bool inPreview: false
    property bool isNext: false
    property bool selected: false
    // Outro item está sendo solto em cima deste (vai agrupar).
    property bool groupTarget: false

    readonly property bool marked: onAir || inPreview || selected || groupTarget
    readonly property string title: cue.length > 0 ? cue : name

    radius: 7
    color: Theme.card
    border.width: marked ? 2 : 1
    border.color: onAir ? Theme.program : (inPreview ? Theme.preview : (marked ? Theme.accent : Theme.cardBorder))

    Accessible.role: Accessible.Button
    Accessible.name: card.cue.length > 0 ? qsTr("%1 no input %2").arg(card.cue).arg(card.name) : card.name

    component Badge: Rectangle {
        property int value
        implicitWidth: Math.max(20, badgeText.implicitWidth + 8)
        implicitHeight: 16
        radius: 4
        color: Theme.button
        Text {
            id: badgeText
            anchors.centerIn: parent
            text: String(parent.value).padStart(2, "0")
            color: Theme.text
            font.family: Theme.mono
            font.pixelSize: 10
            font.weight: Font.DemiBold
        }
    }

    component Tag: Rectangle {
        property string label
        implicitWidth: tagText.implicitWidth + 10
        implicitHeight: 16
        radius: 4
        Text {
            id: tagText
            anchors.centerIn: parent
            text: parent.label
            color: Theme.textOnPrimary
            font.family: Theme.sans
            font.pixelSize: 9
            font.weight: Font.Bold
            font.letterSpacing: 0.5
        }
    }

    // Toques na duração editável são dela (duplo clique edita): o cartão ignora, senão o
    // duplo clique para editar também levaria o item ao ar.
    function onDurationBadge(point) {
        const local = card.mapToItem(durationEdit, point.x, point.y)
        return durationEdit.visible && durationEdit.editable && durationEdit.contains(local)
    }

    TapHandler {
        id: tap
        onTapped: point => {
            if (!card.onDurationBadge(point.position))
                App.rundown.click(card.itemId, tap.point.modifiers)
        }
        onDoubleTapped: point => {
            if (!card.onDurationBadge(point.position))
                App.rundown.take(card.itemId)
        }
    }
    HoverHandler {
        id: hover
        cursorShape: Qt.PointingHandCursor
    }

    // --- Compacto ----------------------------------------------------------------------
    Item {
        visible: card.compact
        anchors.fill: parent
        anchors.margins: 3

        Badge {
            id: compactBadge
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            implicitWidth: parent.width
            value: card.number
        }
        Text {
            anchors.centerIn: parent
            anchors.verticalCenterOffset: compactBadge.height / 2
            width: parent.height - compactBadge.height - 8
            rotation: -90
            text: card.title
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 11
            font.weight: Font.DemiBold
            elide: Text.ElideRight
            horizontalAlignment: Text.AlignHCenter
        }
    }

    // --- Inteiro -----------------------------------------------------------------------
    Item {
        visible: !card.compact
        anchors.fill: parent
        anchors.margins: 3

        Row {
            id: title
            width: parent.width
            height: 22
            spacing: 5

            Badge {
                anchors.verticalCenter: parent.verticalCenter
                value: card.number
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                // 30: número e espaço; o ícone do tipo e o × dividem a mesma vaga de 18 + 5.
                width: parent.width - 30 - 23
                text: card.title
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 12
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }
            InputKindIcon {
                anchors.verticalCenter: parent.verticalCenter
                visible: !remove.visible && path.length > 0
                size: 14
                kind: card.kind
            }
            TButton {
                id: remove
                anchors.verticalCenter: parent.verticalCenter
                visible: hover.hovered
                implicitWidth: 18
                implicitHeight: 18
                leftPadding: 0
                rightPadding: 0
                textSize: 11
                text: "×"
                Accessible.name: qsTr("Tirar %1 da programação").arg(card.title)
                onClicked: App.rundown.remove(card.itemId)
            }
        }

        Item {
            id: thumb
            anchors.top: title.bottom
            anchors.topMargin: 3
            width: parent.width
            height: Math.min(parent.height - title.height - 3, Math.round(width * 9 / 16))
            clip: true

            VideoView {
                anchors.fill: parent
                inputId: card.inputId
                compact: true
            }
            ThumbnailView {
                anchors.fill: parent
                host: App.thumbnails
                target: VideoTarget.Input
                inputId: card.inputId
            }

            Tag {
                visible: card.onAir || card.inPreview || card.isNext
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 4
                label: card.onAir ? qsTr("NO AR") : (card.inPreview ? qsTr("PREVIEW") : qsTr("A SEGUIR"))
                color: card.onAir ? Theme.programLabel : (card.inPreview ? Theme.previewLabel : Theme.primary)
            }

            Rectangle {
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.margins: 4
                width: durationEdit.implicitWidth + 8
                height: 18
                radius: 4
                color: Theme.videoBackdrop
                opacity: 0.9

                RundownInlineEdit {
                    id: durationEdit
                    anchors.fill: parent
                    anchors.leftMargin: 4
                    anchors.rightMargin: 4
                    text: card.duration
                    color: Theme.videoLabel
                    mono: true
                    pixelSize: 10
                    // Mídia com duração conhecida manda; os outros itens têm duração prevista.
                    editable: !card.hasMedia
                    accessibleName: qsTr("Duração prevista de %1").arg(card.title)
                    onCommitted: value => App.rundown.setPlannedDuration(card.itemId, value)
                }
            }
        }
    }
}
