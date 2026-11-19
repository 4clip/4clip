pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Cartão de input da grade. Clique na miniatura: manda para o preview; duplo clique: leva ao ar.
// Cmd/Ctrl-clique e Shift-clique só selecionam (não mexem no preview); arrastar a miniatura leva
// o cartão (ou a seleção) para outra posição ou para uma aba. Quem decide é a grade (InputGrid).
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
    required property int mediaPosition
    required property int mediaDuration
    required property int mediaState
    required property int kind
    required property string pluginStatus
    required property int missingFiles

    // Marcado com Cmd/Shift-clique (a grade guarda a seleção).
    property bool selected: false
    // Tempo restante e progresso da mídia (App.media.status); vazio sem mídia.
    property var media: ({})

    readonly property bool isProgram: App.switcher.programId === inputId
    readonly property bool isPreview: App.switcher.previewId === inputId

    // Clique no nome ou botão direito em qualquer parte do cartão.
    signal propertiesRequested(int inputId)
    // Clique simples (já mandou ao preview), Cmd-clique e Shift-clique.
    signal clicked(int inputId)
    signal toggleRequested(int inputId)
    signal extendRequested(int inputId)
    // Arraste da miniatura, em coordenadas da cena.
    signal dragStarted(int inputId)
    signal dragMoved(point scenePosition)
    signal dragFinished()

    function refreshMedia() { media = App.media.status(inputId) }
    onMediaPositionChanged: refreshMedia()
    onMediaDurationChanged: refreshMedia()
    onMediaStateChanged: refreshMedia()
    Component.onCompleted: refreshMedia()

    implicitHeight: thumb.y + thumb.height + Theme.inputCardFooter
    radius: Theme.radiusCard
    color: Theme.card
    readonly property int frameWidth: isProgram || isPreview ? 2 : 1
    readonly property color frameColor: isProgram ? Theme.program : (isPreview ? Theme.preview : (selected ? Theme.accent : Theme.cardBorder))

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
            color: Theme.textOnPrimary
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

        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Mandar %1 ao preview").arg(card.name)
        Accessible.description: qsTr("Duplo clique leva ao ar. Cmd ou Shift-clique seleciona; arraste para reordenar ou para uma aba.")
        Accessible.selected: card.selected
        Accessible.onPressAction: App.switcher.selectPreview(card.inputId)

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

        // Input de plugin: estado e botões do plugin (ex.: Hinário).
        Loader {
            anchors.fill: parent
            active: card.kind === InputKind.Plugin
            sourceComponent: PluginCardActions {
                inputId: card.inputId
                status: card.pluginStatus
            }
        }

        InputCardMedia {
            anchors.fill: parent
            status: card.media
            barColor: card.isProgram ? Theme.program : Theme.accent
        }

        // Realce discreto da seleção: um véu na cor de destaque.
        Rectangle {
            anchors.fill: parent
            visible: card.selected
            color: Theme.accent
            opacity: 0.16
        }

        Rectangle {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.margins: 6
            width: 20
            height: 20
            radius: 4
            color: card.selected ? Theme.primary : Theme.videoOverlay
            Text {
                anchors.centerIn: parent
                text: card.number
                color: card.selected ? Theme.textOnStrong : Theme.videoLabel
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

        // Arquivo movido ou apagado: o painel de propriedades tem o "Localizar…". Numa Lista
        // ou em Slides fica logo acima do contador "1/3" (SequenceControls).
        Rectangle {
            visible: card.missingFiles > 0
            anchors.left: parent.left
            anchors.bottom: parent.bottom
            anchors.margins: 6
            anchors.bottomMargin: card.sequenceCount > 0 ? 6 + 18 + 4 : 6
            implicitWidth: missingLabel.implicitWidth + 12
            implicitHeight: 18
            radius: 4
            color: Theme.warningBg
            border.color: Theme.warningBorder
            Accessible.role: Accessible.StaticText
            Accessible.name: missingLabel.text
            Text {
                id: missingLabel
                anchors.centerIn: parent
                text: card.missingFiles === 1 ? qsTr("⚠ ARQUIVO FALTANDO") : qsTr("⚠ %1 ARQUIVOS FALTANDO").arg(card.missingFiles)
                color: Theme.warningText
                font.family: Theme.sans
                font.pixelSize: 10
                font.weight: Font.Bold
                font.letterSpacing: 0.5
            }
        }

        InputCardPointer {
            anchors.fill: parent
            inputId: card.inputId
            onClicked: id => card.clicked(id)
            onToggleRequested: id => card.toggleRequested(id)
            onExtendRequested: id => card.extendRequested(id)
            onDragStarted: id => card.dragStarted(id)
            onDragMoved: point => card.dragMoved(point)
            onDragFinished: card.dragFinished()
            onPropertiesRequested: id => card.propertiesRequested(id)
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

        InputCardActions {
            Layout.fillWidth: true
            inputId: card.inputId
            name: card.name
            muted: card.muted
            isProgram: card.isProgram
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
