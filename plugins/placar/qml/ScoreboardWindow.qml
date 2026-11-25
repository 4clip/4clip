import QtQuick
import QtQuick.Layouts
import FourclipUi

// Janela Placar (mockup ScoreboardControl): operação rápida durante o jogo, não modal. Os dois
// times com botões grandes, o período com ‹ ›, o relógio no centro, Desfazer e Zerar no rodapé e
// "No ar agora". Mostra o jogo do preset (o mesmo de todos os inputs Placar). Abre pelo botão da
// aba, pelo "Abrir" do cartão ou pelo atalho; Esc fecha. Não lembra posição nem tamanho (o plugin
// não tem onde guardar isso ainda).
Window {
    id: window

    required property var controller
    property var hostWindow
    readonly property var sport: controller.sportOptions.find(option => option.key === controller.sport) || ({})
    // Na largura mínima (860), os times encolhem até padMinimumWidth e o centro (relógio, ajustes
    // e acréscimos) nunca fica menor que centerMinimumWidth: nada passa por cima de nada.
    readonly property int padWidth: 330
    readonly property int padMinimumWidth: 200
    readonly property int centerMinimumWidth: 380

    transientParent: hostWindow
    title: qsTr("Placar")
    width: 1120
    height: 700
    minimumWidth: 860
    minimumHeight: 520
    color: Theme.panel
    visible: controller.windowOpen
    onClosing: window.controller.windowOpen = false

    Shortcut {
        sequence: "Esc"
        onActivated: window.controller.windowOpen = false
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        ScoreboardWindowHeader {
            Layout.fillWidth: true
            controller: window.controller
            subtitle: window.controller.hasMatch
                      ? qsTr("%1 · %2 × %3").arg(window.sport.label || "").arg(window.controller.home.name || "")
                            .arg(window.controller.away.name || "")
                      : ""
            onCloseRequested: window.controller.windowOpen = false
        }

        Text {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: 48
            visible: !window.controller.hasMatch
            text: qsTr("Nenhum placar neste preset. Adicione um input Placar em Adicionar input › Plugins.")
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 14
            wrapMode: Text.WordWrap
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: 16
            visible: window.controller.hasMatch
            spacing: 12

            ResumeBanner {
                Layout.fillWidth: true
                controller: window.controller
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 16

                TeamScorePad {
                    Layout.fillWidth: true
                    Layout.preferredWidth: window.padWidth
                    Layout.minimumWidth: window.padMinimumWidth
                    Layout.maximumWidth: window.padWidth
                    Layout.fillHeight: true
                    controller: window.controller
                    side: "home"
                    sideLabel: qsTr("Casa")
                    team: window.controller.home
                    showName: true
                    numberSize: 96
                    buttonHeight: 64
                }
                ScoreboardWindowCenter {
                    Layout.fillWidth: true
                    Layout.minimumWidth: window.centerMinimumWidth
                    Layout.fillHeight: true
                    controller: window.controller
                }
                TeamScorePad {
                    Layout.fillWidth: true
                    Layout.preferredWidth: window.padWidth
                    Layout.minimumWidth: window.padMinimumWidth
                    Layout.maximumWidth: window.padWidth
                    Layout.fillHeight: true
                    controller: window.controller
                    side: "away"
                    sideLabel: qsTr("Visitante")
                    team: window.controller.away
                    showName: true
                    numberSize: 96
                    buttonHeight: 64
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 1
            color: Theme.panelBorder
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 64
            Layout.leftMargin: 20
            Layout.rightMargin: 20
            spacing: 10

            MatchActions {
                controller: window.controller
                fillButtons: false
                buttonHeight: 40
            }
            Text {
                Layout.fillWidth: true
                text: qsTr("Atalhos em Configurações › Atalhos: “Placar › Casa +1”, “Placar › Relógio: iniciar / pausar”…")
                horizontalAlignment: Text.AlignRight
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
                elide: Text.ElideLeft
            }
        }
    }
}
