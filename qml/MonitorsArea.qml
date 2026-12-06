import QtQuick
import QtQuick.Layouts

// Faixa dos monitores: preview, transições e program. O tamanho dos monitores respeita a
// largura E a altura que a faixa recebe (a divisão com a grade é do operador ou automática).
Rectangle {
    id: area

    // Altura que a faixa pediria só pela largura (usada no automático da divisão).
    readonly property real wantedHeight: Math.round(monitors.widthLimit * 9 / 16) + monitors.chrome + 2 * padding
    // Abaixo desta altura (notebook de 768 px) a faixa fica compacta: menos margem, sem a legenda
    // dos monitores e a coluna das transições mais baixa. A altura sobra para o vídeo e a divisão
    // com a grade continua arrastável.
    readonly property int compactBelow: 400
    readonly property bool compact: height < compactBelow
    readonly property int padding: compact ? 8 : 12
    // Menor altura em que a coluna das transições ainda cabe inteira.
    readonly property real minimumHeight: transitionColumn.minimumHeight + 2 * padding

    // Configurações › Transições, pedido pela coluna das transições.
    signal transitionSettingsRequested

    clip: true
    radius: Theme.radiusCard
    color: Theme.panel
    border.color: Theme.panelBorder

    RowLayout {
        id: monitors
        x: area.padding
        y: area.padding
        width: area.width - 2 * area.padding
        // A coluna das transições ocupa a altura da faixa (a T-bar encolhe até o mínimo dela).
        height: area.height - 2 * area.padding
        spacing: area.compact ? 8 : 12

        readonly property int transitionWidth: 140
        // Partes fixas do monitor (título, legenda, barras de baixo), iguais nos dois.
        readonly property real chrome: Math.max(previewPanel.chromeHeight, programPanel.chromeHeight)
        readonly property real widthLimit: Math.floor((width - transitionWidth - spacing * 2) / 2)
        readonly property real heightLimit: Math.floor((area.height - 2 * area.padding - chrome) * 16 / 9)
        readonly property real monitorWidth: Math.max(240, Math.min(widthLimit, heightLimit))

        // Sobra de largura (faixa baixa e larga): os monitores ficam centralizados.
        Item { Layout.fillWidth: true }

        MonitorPanel {
            id: previewPanel
            // Layouts filhos esticam por padrão; os monitores ficam no tamanho calculado e as
            // sobras vão para os espaçadores das pontas (centraliza).
            Layout.fillWidth: false
            Layout.preferredWidth: monitors.monitorWidth
            frameWidth: monitors.monitorWidth
            Layout.alignment: Qt.AlignTop
            compact: area.compact
            label: qsTr("PREVIEW")
            tone: Theme.preview
            title: App.inputs.label(App.switcher.previewId) || qsTr("Nenhum input")
            caption: App.inputs.get(App.switcher.previewId).detail || ""
            footer: PreviewBar { Layout.fillWidth: true }

            // Desenho em QML: só no motor simulado. Com a libobs ele aparecia por um instante entre
            // a janela nativa sumir (painel aberto) e a primeira miniatura chegar.
            VideoView {
                anchors.fill: parent
                visible: !App.displays.available
                inputId: App.switcher.previewId
            }

            // Vídeo real (libobs): miniatura enquanto não há janela nativa, depois a janela.
            // Os dois ficam inertes no motor simulado e o placeholder acima aparece.
            ThumbnailView {
                anchors.fill: parent
                visible: !previewSurface.active
                host: App.thumbnails
                target: VideoTarget.Preview
            }

            VideoSurface {
                id: previewSurface
                anchors.fill: parent
                host: App.displays
                target: VideoTarget.Preview
                // Janela nativa fica por cima de diálogos: some com um diálogo modal aberto ou com
                // um popup por cima dela.
                suspended: ModalState.videoSuspended
                popupRects: ModalState.popupRects
            }
        }

        TransitionPanel {
            id: transitionColumn
            Layout.fillWidth: false
            Layout.preferredWidth: monitors.transitionWidth
            Layout.fillHeight: true
            compact: area.compact
            onSettingsRequested: area.transitionSettingsRequested()
        }

        MonitorPanel {
            id: programPanel
            // Layouts filhos esticam por padrão; os monitores ficam no tamanho calculado e as
            // sobras vão para os espaçadores das pontas (centraliza).
            Layout.fillWidth: false
            Layout.preferredWidth: monitors.monitorWidth
            frameWidth: monitors.monitorWidth
            Layout.alignment: Qt.AlignTop
            compact: area.compact
            label: qsTr("PROGRAM")
            tone: Theme.program
            badge: App.externalOutputs.screenOutputShowing ? qsTr("NO TELÃO") : ""
            title: App.inputs.label(App.switcher.programId) || qsTr("Nenhum input")
            caption: App.inputs.get(App.switcher.programId).detail || ""
            footer: ProgramBar { Layout.fillWidth: true }

            ProgramComposite {
                anchors.fill: parent
                visible: !App.displays.available // só no motor simulado (ver o preview)
            }

            ThumbnailView {
                anchors.fill: parent
                visible: !programSurface.active
                host: App.thumbnails
                target: VideoTarget.Program
            }

            VideoSurface {
                id: programSurface
                anchors.fill: parent
                host: App.displays
                target: VideoTarget.Program
                suspended: ModalState.videoSuspended
                popupRects: ModalState.popupRects
            }
        }

        Item { Layout.fillWidth: true }
    }

    // Alvos do tour do primeiro evento (TourOverlay).
    TourTarget { name: "transitions"; item: transitionColumn }
    TourTarget { name: "program"; item: programPanel }
}
