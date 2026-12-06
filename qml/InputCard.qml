pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Cartão de input da grade. Clique na miniatura: manda para o preview; duplo clique: leva ao ar.
// Cmd/Ctrl-clique e Shift-clique só selecionam (não mexem no preview); arrastar a miniatura leva
// o cartão (ou a seleção) para outra posição ou para uma aba. Quem decide é a grade (InputGrid).
// "Cut": manda direto para o program. 1–3: liga ou desliga como overlay. Engrenagem: as opções do
// input. Botão direito: minimiza (coluna estreita com o nome na vertical) ou restaura.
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
    required property int signalState
    required property var audio // InputAudio::toMap (modo do som, volume da faixa)
    required property bool minimized

    // Marcado com Cmd/Shift-clique (a grade guarda a seleção).
    property bool selected: false
    // Altura da miniatura (16:9 pela largura) e rodapé compacto, só com o nome e os botões: a
    // grade baixa encolhe os dois para os botões caberem (InputGrid).
    property real thumbHeight: Math.round((width - 2 * thumbInset) * 9 / 16)
    property bool compact: false
    // Tempo restante e progresso da mídia (App.media.status); vazio sem mídia.
    property var media: ({})

    readonly property bool isProgram: App.switcher.programId === inputId
    readonly property bool isPreview: App.switcher.previewId === inputId

    // Clique no nome ou a engrenagem.
    signal propertiesRequested(int inputId)
    // Botão direito em qualquer parte do cartão.
    signal minimizeRequested(int inputId)
    // Minimizado com o mouse em cima: a grade mostra o InputCardPeek ao lado.
    readonly property bool peeking: minimized && minimizedView.hovered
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

    implicitHeight: thumb.y + thumb.height + (compact ? Theme.inputCardFooterCompact : Theme.inputCardFooter)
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

    // O mouse no cartão, igual no normal e no minimizado (a grade decide o resto).
    component CardPointer: InputCardPointer {
        inputId: card.inputId
        onClicked: id => card.clicked(id)
        onToggleRequested: id => card.toggleRequested(id)
        onExtendRequested: id => card.extendRequested(id)
        onDragStarted: id => card.dragStarted(id)
        onDragMoved: point => card.dragMoved(point)
        onDragFinished: card.dragFinished()
        onMinimizeRequested: id => card.minimizeRequested(id)
    }

    InputCardMinimized {
        id: minimizedView
        anchors.fill: parent
        visible: card.minimized
        number: card.number
        name: card.name
        isProgram: card.isProgram
        isPreview: card.isPreview
        selected: card.selected
        Accessible.role: Accessible.Button
        Accessible.name: qsTr("%1, minimizado. Mandar ao preview").arg(card.name)
        Accessible.onPressAction: App.switcher.selectPreview(card.inputId)

        CardPointer { anchors.fill: parent }
    }

    // Miniatura dentro da borda; os cantos arredondados vêm do CardFrame, por cima.
    Rectangle {
        id: thumb
        visible: !card.minimized
        x: card.thumbInset
        y: card.thumbInset
        width: parent.width - 2 * card.thumbInset
        height: card.thumbHeight
        color: Theme.video

        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Mandar %1 ao preview").arg(card.name)
        Accessible.description: qsTr("Duplo clique leva ao ar. Cmd ou Shift-clique seleciona; arraste para reordenar ou para uma aba.")
        Accessible.selected: card.selected
        Accessible.onPressAction: App.switcher.selectPreview(card.inputId)

        // Desenho em QML só no motor simulado. Com a libobs ele nem é criado: eram ~15 itens
        // escondidos por cartão, recriados a cada troca de aba.
        Loader {
            anchors.fill: parent
            active: !App.thumbnails.available
            sourceComponent: VideoView {
                inputId: card.inputId
                compact: true
            }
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
            // Plugin tem os próprios botões (PluginCardActions); a posição dele vai para a barra
            // sob os monitores.
            count: card.kind === InputKind.Plugin ? 0 : card.sequenceCount
            positionBottomMargin: card.media.timeline === true ? 6 + 22 + 4 : 6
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

        // Acima do InputCardPointer (z): o ▶ recebe o clique; o resto da barra passa para ele.
        InputCardTransport {
            z: 1
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            inputId: card.inputId
            name: card.name
            status: card.media
            alwaysOn: card.audio.audioMode === "alwaysOn"
            muted: card.muted
            missingFile: card.missingFiles > 0
        }

        // Realce discreto da seleção: um véu na cor de destaque.
        Rectangle {
            anchors.fill: parent
            visible: card.selected
            color: Theme.accent
            opacity: 0.16
        }

        InputCardNumber {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.margins: 6
            number: card.number
            selected: card.selected
        }

        // Som saindo sem o vídeo no program: "SOM NO AR" no lugar do PREVIEW (a borda verde já diz).
        readonly property bool soundOffScreen: App.inputSound.revision >= 0 && App.inputSound.offScreenOf(card.inputId)

        Tag {
            visible: card.isProgram || card.isPreview || thumb.soundOffScreen
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 6
            label: card.isProgram ? qsTr("PROGRAM") : thumb.soundOffScreen ? qsTr("SOM NO AR") : qsTr("PREVIEW")
            fill: card.isProgram || thumb.soundOffScreen ? Theme.programLabel : Theme.previewLabel
            Accessible.name: thumb.soundOffScreen ? qsTr("O som de %1 está saindo sem o vídeo estar no ar").arg(card.name) : label
        }

        InputCardSoundMeter {
            visible: App.inputLibrary.hasAudio(card.kind) && soundState !== InputSound.Muted
            anchors.right: parent.right
            anchors.rightMargin: 4
            anchors.top: parent.top
            anchors.topMargin: 30
            anchors.bottom: parent.bottom
            anchors.bottomMargin: card.media.timeline === true ? 22 + 4 : 6
            inputId: card.inputId
        }

        InputCardBadges {
            anchors.left: parent.left
            anchors.bottom: parent.bottom
            anchors.margins: 6
            // Acima da barra de mídia (Vídeo, Lista) e da posição da Lista/Slides.
            anchors.bottomMargin: card.media.timeline === true ? 6 + 22 + 4 + (card.sequenceCount > 0 ? 18 + 4 : 0)
                                : card.sequenceCount > 0 && card.kind !== InputKind.Plugin ? 6 + 18 + 4 : 6
            missingFiles: card.missingFiles
            signalState: card.signalState
        }

        CardPointer { anchors.fill: parent }
    }

    ColumnLayout {
        visible: !card.minimized
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: thumb.bottom
        anchors.bottom: parent.bottom
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        anchors.topMargin: card.compact ? 5 : 6
        anchors.bottomMargin: card.compact ? 8 : 10 // respiro entre os botões e a borda
        spacing: card.compact ? 5 : 6

        Column {
            Layout.fillWidth: true
            spacing: 1

            TapHandler {
                onTapped: card.propertiesRequested(card.inputId)
            }
            TapHandler {
                acceptedButtons: Qt.RightButton
                onTapped: card.minimizeRequested(card.inputId)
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
                visible: !card.compact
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
            onOptionsRequested: card.propertiesRequested(card.inputId)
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
