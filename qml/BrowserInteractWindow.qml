import QtQuick
import QtQuick.Layouts
import QtQuick.Window

// Modo Interagir de um input Navegador já adicionado (botão "Interagir" das propriedades; o
// mockup AddBrowser só tem a prévia do diálogo, então a página grande ganha janela própria, como
// o "Interagir" do OBS). Mouse, roda e teclado vão para a página (PageInputArea); Esc ou "Sair"
// terminam. Quem abre, fecha e decide o que vale é App.browserInteraction.
Window {
    id: interact

    readonly property int inputId: App.browserInteraction.input
    readonly property var format: App.videoSettings.format
    readonly property bool onAir: inputId >= 0 && App.switcher.programId === inputId

    title: qsTr("Interagir · %1").arg(App.browserInteraction.inputName)
    width: 1280
    height: 780
    minimumWidth: 640
    minimumHeight: 420
    color: Theme.window
    visible: true

    // Criada só durante o modo Interagir (Loader em PropertiesPanel.qml): abre com o teclado na
    // página.
    Component.onCompleted: {
        requestActivate()
        page.forceActiveFocus()
    }
    onClosing: App.browserInteraction.end()

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 56
            color: Theme.panel

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 12
                spacing: 12

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    Text {
                        Layout.fillWidth: true
                        text: App.browserInteraction.inputName
                        elide: Text.ElideRight
                        color: Theme.text
                        font.family: Theme.sans
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                    }
                    Text {
                        Layout.fillWidth: true
                        text: interact.onAir ? qsTr("No ar: o público vê tudo o que você fizer na página. Esc sai.")
                                           : qsTr("Clique, role e digite na página. Esc sai.")
                        elide: Text.ElideRight
                        color: interact.onAir ? Theme.warningText : Theme.textSecondary
                        font.family: Theme.sans
                        font.pixelSize: 12
                    }
                }
                TButton {
                    text: qsTr("Sair")
                    onClicked: App.browserInteraction.end()
                }
            }

            Rectangle {
                anchors.bottom: parent.bottom
                width: parent.width
                height: 1
                color: Theme.panelBorder
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Theme.video

            // Enquanto o vídeo nativo não aparece, a miniatura (16:9, o quadro esticado nela).
            ThumbnailView {
                anchors.fill: parent
                visible: !video.active
                host: App.thumbnails
                target: VideoTarget.Input
                inputId: interact.inputId
            }

            // A janela nativa deixa os cliques passarem: a área por cima recebe tudo.
            VideoSurface {
                id: video
                anchors.fill: parent
                host: App.displays
                target: VideoTarget.Input
                inputId: interact.inputId
            }

            PageInputArea {
                id: page
                anchors.fill: parent
                controller: App.browserInteraction
                surface: VideoTarget.Input
                frameAspect: video.active && interact.format.height > 0 ? interact.format.width / interact.format.height
                                                                        : 16 / 9
                Accessible.name: qsTr("Página de %1").arg(App.browserInteraction.inputName)
                onExitRequested: App.browserInteraction.end()
            }
        }
    }
}
