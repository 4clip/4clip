pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Cartão de input da grade. Clique na miniatura: manda para o preview.
// "Cut": manda direto para o program. 1–4: liga ou desliga como overlay.
Rectangle {
    id: card

    required property int inputId
    required property int number
    required property string name
    required property string detail
    required property bool muted
    required property int sequenceIndex
    required property int sequenceCount

    readonly property bool isProgram: App.switcher.programId === inputId
    readonly property bool isPreview: App.switcher.previewId === inputId

    // Clique no nome ou botão direito em qualquer parte do cartão.
    signal propertiesRequested(int inputId)

    implicitHeight: thumb.y + thumb.height + Theme.inputCardFooter
    radius: Theme.radiusCard
    color: Theme.card
    readonly property int frameWidth: isProgram || isPreview ? 2 : 1
    readonly property color frameColor: isProgram ? Theme.program : (isPreview ? Theme.preview : Theme.cardBorder)

    component Tag: Rectangle {
        property string label
        property color fill
        implicitWidth: tagText.implicitWidth + 10
        implicitHeight: 18
        radius: 4
        color: fill
        Text {
            id: tagText
            anchors.centerIn: parent
            text: parent.label
            color: "#FFFFFF"
            font.family: Theme.sans
            font.pixelSize: 10
            font.weight: Font.Bold
            font.letterSpacing: 0.5
        }
    }

    // Recuo fixo (a borda mais grossa, do selecionado): assim todos os cartões têm a mesma
    // altura e a grade não desalinha quando o program ou o preview mudam.
    readonly property int thumbInset: 2

    // Miniatura dentro da borda; os cantos arredondados vêm do CardFrame, por cima.
    Item {
        id: thumb
        x: card.thumbInset
        y: card.thumbInset
        width: parent.width - 2 * card.thumbInset
        height: Math.round(width * 9 / 16)

        VideoView {
            anchors.fill: parent
            inputId: card.inputId
            compact: true
        }

        // Quadro real do input (libobs). Por ser um item QML comum, rola com a grade e
        // fica por baixo do número e do selo PROGRAM/PREVIEW.
        ThumbnailView {
            anchors.fill: parent
            host: App.thumbnails
            target: VideoTarget.Input
            inputId: card.inputId
        }

        // Lista e Slides: posição e setas ‹ › sobre a miniatura.
        SequenceControls {
            anchors.fill: parent
            inputId: card.inputId
            index: card.sequenceIndex
            count: card.sequenceCount
        }

        Rectangle {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.margins: 6
            width: 20
            height: 20
            radius: 4
            color: "#CC0B0C0F"
            Text {
                anchors.centerIn: parent
                text: card.number
                color: Theme.text
                font.family: Theme.mono
                font.pixelSize: 11
                font.weight: Font.DemiBold
            }
        }

        Tag {
            visible: card.isProgram || card.isPreview
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 6
            label: card.isProgram ? qsTr("PROGRAM") : qsTr("PREVIEW")
            fill: card.isProgram ? Theme.programLabel : Theme.previewLabel
        }

        TapHandler {
            onTapped: App.switcher.selectPreview(card.inputId)
            onDoubleTapped: {
                App.switcher.selectPreview(card.inputId)
                App.switcher.quickPlay()
            }
        }

        HoverHandler { cursorShape: Qt.PointingHandCursor }

        TapHandler {
            acceptedButtons: Qt.RightButton
            onTapped: card.propertiesRequested(card.inputId)
        }
    }

    ColumnLayout {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: thumb.bottom
        anchors.bottom: parent.bottom
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        anchors.topMargin: 6
        anchors.bottomMargin: 10 // respiro entre os botões e a borda
        spacing: 6

        Column {
            Layout.fillWidth: true
            spacing: 1

            TapHandler {
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                onTapped: card.propertiesRequested(card.inputId)
            }
            HoverHandler { cursorShape: Qt.PointingHandCursor }

            Text {
                width: parent.width
                text: card.name
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 13
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }
            Text {
                width: parent.width
                text: card.detail
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 11
                elide: Text.ElideRight
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 3

            Repeater {
                model: 4

                delegate: TButton {
                    required property int index
                    readonly property bool active: App.overlays.channels[index] === card.inputId

                    implicitWidth: 20
                    implicitHeight: 20
                    leftPadding: 0
                    rightPadding: 0
                    textSize: 10
                    text: index + 1
                    fill: active ? Theme.primary : Theme.button
                    stroke: active ? Theme.accent : Theme.fieldBorder
                    ink: active ? "#FFFFFF" : Theme.textButton
                    Accessible.name: (active ? qsTr("Tirar %1 do overlay %2") : qsTr("Colocar %1 no overlay %2")).arg(card.name).arg(index + 1)
                    onClicked: App.overlays.toggle(index, card.inputId)
                }
            }

            Item { Layout.fillWidth: true }

            TButton {
                implicitWidth: 22
                implicitHeight: 20
                leftPadding: 0
                rightPadding: 0
                textSize: 10
                text: card.muted ? "×" : "♪"
                fill: card.muted ? Theme.dangerBg : Theme.button
                stroke: card.muted ? Theme.dangerBorder : Theme.fieldBorder
                ink: card.muted ? Theme.dangerText : Theme.textButton
                Accessible.name: (card.muted ? qsTr("Tirar mudo de %1") : qsTr("Mutar %1")).arg(card.name)
                onClicked: App.inputs.toggleMute(card.inputId)
            }

            TButton {
                implicitWidth: 34
                implicitHeight: 20
                leftPadding: 0
                rightPadding: 0
                textSize: 10
                text: qsTr("Cut")
                fill: Theme.dangerBg
                stroke: Theme.dangerBorder
                ink: Theme.dangerText
                enabled: !card.isProgram && !App.switcher.transitioning
                Accessible.name: qsTr("Cortar %1 direto para o program").arg(card.name)
                onClicked: App.switcher.cutDirect(card.inputId)
            }
        }
    }

    // Por cima de tudo: arredonda os cantos da miniatura e desenha a borda.
    CardFrame {
        anchors.fill: parent
        radius: card.radius
        outsideColor: Theme.panel
        borderColor: card.frameColor
        borderWidth: card.frameWidth
    }
}
