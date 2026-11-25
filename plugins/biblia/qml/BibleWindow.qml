pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import FourclipUi
import FourclipBiblia

// Janela Bíblia: mesa de trabalho fora do ar (não modal). Busca, a passagem com os versículos,
// "Apresentar agora" (troca a passagem dos inputs Bíblia, sem cortar, a partir do versículo
// escolhido), "Pôr na fila" e a fila do
// evento. Abre pelo botão da aba, pela lupa do cartão ou pelo atalho; Esc fecha. Não lembra a
// posição nem o tamanho (o plugin não tem onde guardar isso ainda).
Window {
    id: window

    required property var controller
    property var hostWindow
    readonly property var hub: controller.hub
    readonly property var versions: controller.versions
    property string message: ""

    // Recusado: o hub diz por quê (sem input Bíblia, passagem sem texto na versão).
    function act(done, passage) {
        window.message = done ? "" : window.hub.refusal(passage)
    }

    transientParent: hostWindow
    title: qsTr("Bíblia")
    width: 1120
    height: 700
    minimumWidth: 860
    minimumHeight: 520
    color: Theme.panel
    visible: hub.windowOpen
    onClosing: window.hub.windowOpen = false

    Shortcut {
        sequence: "Esc"
        onActivated: window.hub.windowOpen = false
    }

    BiblePicker {
        id: passagePicker
        library: window.controller.library
        versionId: window.versions.installedCount > 0 ? window.versions.installed[0].id : ""
    }
    VerseFinder {
        id: verseFinder
        library: window.controller.library
        versionId: passagePicker.versionId
    }

    // Sem versão baixada: só a lista para baixar.
    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 560)
        visible: window.versions.installedCount === 0
        spacing: 12

        Text {
            Layout.fillWidth: true
            text: qsTr("Baixe uma versão da Bíblia para usar sem internet.")
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 14
            wrapMode: Text.WordWrap
        }
        VersionDownloadsCard {
            Layout.fillWidth: true
            versions: window.versions
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 14
        visible: window.versions.installedCount > 0
        spacing: 16

        ReferenceSearch {
            Layout.preferredWidth: 300
            Layout.alignment: Qt.AlignTop
            picker: passagePicker
            finder: verseFinder
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 10

            PassagePicker {
                Layout.fillWidth: true
                picker: passagePicker
                versions: window.versions
            }
            VerseList {
                Layout.fillWidth: true
                Layout.fillHeight: true
                model: passagePicker.verses
                // O escolhido aqui não é o atual da leitura: é onde "Apresentar agora" começa.
                badge: qsTr("ESCOLHIDO")
                onPicked: number => passagePicker.pickVerse(number)
            }
            Text {
                Layout.fillWidth: true
                visible: window.message.length > 0
                text: window.message
                color: Theme.warningText
                font.family: Theme.sans
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Item { Layout.fillWidth: true }
                TButton {
                    implicitHeight: 36
                    enabled: passagePicker.valid
                    text: qsTr("Pôr na fila")
                    onClicked: {
                        const passage = passagePicker.passage()
                        window.act(window.hub.enqueue(passage), passage)
                    }
                }
                TButton {
                    implicitHeight: 36
                    enabled: passagePicker.valid
                    text: qsTr("Apresentar agora")
                    fill: Theme.primary
                    stroke: Theme.primary
                    ink: Theme.textOnPrimary
                    onClicked: {
                        const passage = passagePicker.passage()
                        window.act(window.hub.present(passage), passage)
                    }
                }
            }
        }

        Flickable {
            id: queueScroll
            Layout.preferredWidth: 320
            Layout.fillHeight: true
            contentHeight: queue.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {}

            ReadingQueue {
                id: queue
                width: queueScroll.width
                hub: window.hub
                manageQueue: true
            }
        }
    }
}
