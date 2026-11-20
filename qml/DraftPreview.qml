import QtQuick
import QtQuick.Layouts
import QtQuick.Shapes

// Prévia ao vivo do diálogo "Adicionar input" (mockups Add*.dc.html, coluna da direita): o
// quadro que o motor faz do rascunho (App.draftPreview, VideoTarget.Draft), fora do ar. Uma
// câmera que já é input do projeto não abre de novo: mostra a miniatura daquele input. Quem
// manda o rascunho e limpa ao fechar é o AddInputDialog; aqui só se mostra o estado.
ColumnLayout {
    id: root

    readonly property int status: App.draftPreview.status
    readonly property bool sharing: status === DraftPreviewController.Sharing
    readonly property bool live: status === DraftPreviewController.Showing
                                 || status === DraftPreviewController.Pending || sharing
    readonly property bool capture: App.draftPreview.feed === DraftPreviewController.CaptureFeed
    readonly property bool streaming: App.draftPreview.signalState !== InputSignal.None
    // Imagem e vídeo: "PREVIEW" (AddImage, AddVideo); sem prévia ao vivo também, para não prometer.
    readonly property bool plainTitle: App.draftPreview.feed === DraftPreviewController.FileFeed
                                       || status === DraftPreviewController.Unsupported
    property string tag: ""

    spacing: 10

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        Rectangle {
            implicitWidth: 8
            implicitHeight: 8
            radius: 4
            color: root.status === DraftPreviewController.Showing || root.sharing ? Theme.preview
                 : root.status === DraftPreviewController.Problem ? Theme.warning
                 : Theme.neutralDot
        }
        Text {
            text: root.plainTitle ? qsTr("PREVIEW") : qsTr("PREVIEW AO VIVO")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11
            font.weight: Font.Bold
            font.letterSpacing: 1.2
        }
        Item { Layout.fillWidth: true }
        // Selo curto do tipo (Navegador com fundo transparente: "SEM FUNDO").
        Rectangle {
            visible: root.tag.length > 0
            implicitWidth: tagText.implicitWidth + 12
            implicitHeight: 20
            radius: 4
            color: Theme.button
            Text {
                id: tagText
                anchors.centerIn: parent
                text: root.tag
                color: Theme.textButton
                font.family: Theme.sans
                font.pixelSize: 10
                font.weight: Font.Bold
            }
        }
        // Stream: o sinal que o motor mede (conectando, recebendo, sem sinal).
        InputSignalBadge {
            visible: root.streaming && root.live
            signalState: App.draftPreview.signalState
        }
        // Com selo (Navegador sem fundo), o cabeçalho fica como no mockup: só o selo.
        Text {
            visible: !root.streaming && root.tag.length === 0
            text: root.status === DraftPreviewController.Problem ? (root.capture ? qsTr("Sem sinal") : "")
                : !root.live ? ""
                : root.capture ? qsTr("Recebendo")
                : qsTr("Só aqui, não vai ao ar")
            color: root.status === DraftPreviewController.Problem ? Theme.warningText
                 : root.capture ? Theme.success
                 : Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
        }
    }

    Rectangle {
        Layout.fillWidth: true
        Layout.preferredHeight: Math.round(width * 9 / 16)
        radius: Theme.radiusControl
        color: root.status === DraftPreviewController.Problem ? Theme.field : Theme.card
        border.color: Theme.cardBorder
        clip: true

        ThumbnailView {
            id: frame
            anchors.fill: parent
            anchors.margins: 1
            visible: root.live
            host: App.thumbnails
            target: root.sharing ? VideoTarget.Input : VideoTarget.Draft
            inputId: App.draftPreview.sharedInput
        }

        // "Permitir interação" do Navegador: mouse e teclado vão para a página da prévia. A
        // miniatura sai sempre 16:9 (o quadro esticado nela), daí a proporção fixa. Esc tira o
        // foco da página e o devolve ao diálogo; um segundo Esc fecha o diálogo.
        PageInputArea {
            anchors.fill: frame
            enabled: App.browserInteraction.draftInteractive
            controller: App.browserInteraction
            surface: VideoTarget.Draft
            frameAspect: 16 / 9
            Accessible.name: qsTr("Página da prévia")
            onExitRequested: root.forceActiveFocus()
        }

        Rectangle {
            visible: App.browserInteraction.draftInteractive
            x: 6
            y: 6
            implicitWidth: interactText.implicitWidth + 12
            implicitHeight: 18
            radius: 4
            color: Theme.previewLabel
            Text {
                id: interactText
                anchors.centerIn: parent
                text: qsTr("CLIQUE PARA INTERAGIR")
                color: Theme.textOnPrimary
                font.family: Theme.sans
                font.pixelSize: 10
                font.weight: Font.Bold
            }
        }

        Text {
            visible: !(root.live && frame.hasImage)
            anchors.centerIn: parent
            width: parent.width - 32
            text: root.status === DraftPreviewController.Problem ? App.draftPreview.problem
                : root.sharing ? qsTr("Sem imagem do input %1 agora.").arg(App.draftPreview.sharedName)
                : root.live ? qsTr("Preparando a prévia…")
                : root.status === DraftPreviewController.Unsupported
                  ? qsTr("A prévia aparece no cartão depois de adicionar.")
                  : qsTr("Escolha a fonte ao lado.")
            color: root.status === DraftPreviewController.Problem ? Theme.warningText : Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }
    }

    Text {
        Layout.fillWidth: true
        visible: root.sharing
        text: qsTr("Esta fonte já é o input %1: a prévia mostra a imagem dele, sem abrir a câmera ou a porta de novo.")
              .arg(App.draftPreview.sharedName)
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    // Stream que escuta numa porta já tomada (o selo diz PORTA EM USO): o que fazer.
    Text {
        Layout.fillWidth: true
        visible: root.streaming && App.draftPreview.signalState === InputSignal.PortInUse
        text: qsTr("A porta escolhida está em uso por outro programa. Feche-o ou escolha outra porta.")
        color: Theme.dangerText
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    // Controles do vídeo (AddVideo.dc.html). TODO(etapa 3): tocar/pausar e voltar ao ponto de
    // entrada do vídeo do rascunho, com a regra no DraftPreviewController; hoje ele toca em
    // loop e mudo, então os botões ficam desligados.
    RowLayout {
        Layout.fillWidth: true
        visible: App.draftPreview.timeline && root.live
        spacing: 8

        IconButton {
            accessibleName: qsTr("Pausar")
            iconPath: "M7 5h4v14H7zM13 5h4v14h-4z"
        }
        IconButton {
            accessibleName: qsTr("Voltar ao ponto de entrada")
            iconPath: "M6 5v14h2V5zM18 5l-9 7 9 7z"
        }
        Item { Layout.fillWidth: true }
    }

    // Botão de ícone 36 × 36 no estilo do TButton; o desenho vem de um caminho SVG 24 × 24.
    component IconButton: TButton {
        id: button

        property string iconPath
        property string accessibleName

        enabled: false
        implicitWidth: 36
        implicitHeight: 36
        leftPadding: 0
        rightPadding: 0
        Accessible.name: accessibleName

        Shape {
            anchors.centerIn: parent
            width: 24
            height: 24
            scale: 16 / 24
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeWidth: 0
                strokeColor: "transparent"
                fillColor: Theme.text
                PathSvg { path: button.iconPath }
            }
        }
    }
}
