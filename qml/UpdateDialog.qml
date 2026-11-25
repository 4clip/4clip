pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Diálogo da atualização (design/mockup/Updates.dc.html, item 2): o que mudou, baixar, progresso
// e "Reiniciar e instalar". Abre pelo aviso da barra, pelo menu ou por Configurações › Sobre.
// Quem decide o que pode (no ar, sem permissão) é o App.updates; aqui só se mostra e se pede.
Popup {
    id: dialog

    readonly property var updates: App.updates
    readonly property UpdateTexts texts: UpdateTexts {}
    readonly property int updateState: updates.state
    readonly property bool hasRelease: updateState === UpdateController.State.Available
                                       || updateState === UpdateController.State.Downloading
                                       || updateState === UpdateController.State.Ready

    // "Procurar atualizações…": procura e mostra o resultado aqui.
    function checkAndOpen() {
        dialog.updates.checkNow()
        dialog.open()
    }

    modal: true
    dim: true
    padding: 0
    width: Math.min(560, (parent ? parent.width : 560) - 48)
    height: Math.min(implicitHeight, (parent ? parent.height : 600) - 48)
    anchors.centerIn: Overlay.overlay
    closePolicy: Popup.CloseOnEscape

    ModalTracker { watched: dialog }
    Overlay.modal: Rectangle { color: Theme.scrim }

    background: Rectangle {
        radius: Theme.radiusWindow
        color: Theme.panel
        border.color: Theme.panelBorder
    }

    contentItem: ColumnLayout {
        spacing: 0

        DialogHeader {
            Layout.fillWidth: true
            title: dialog.updateState === UpdateController.State.Ready ? qsTr("Atualização pronta")
                 : dialog.updateState === UpdateController.State.Downloading ? qsTr("Baixando a atualização")
                 : dialog.updateState === UpdateController.State.Available ? qsTr("Versão nova do 4clip")
                 : qsTr("Atualizações do 4clip")
            subtitle: qsTr("Você tem a versão %1").arg(dialog.updates.currentVersion)
            onCloseRequested: dialog.close()
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.panelBorder }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.margins: 20
            spacing: 14

            Text {
                Layout.fillWidth: true
                visible: !dialog.hasRelease
                text: dialog.texts.status()
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }

            RowLayout {
                Layout.fillWidth: true
                visible: dialog.hasRelease
                spacing: 10

                Text {
                    text: qsTr("4clip %1").arg(dialog.updates.availableVersion)
                    color: Theme.text
                    font.family: Theme.sans
                    font.pixelSize: 18
                    font.weight: Font.DemiBold
                }
                Text {
                    Layout.fillWidth: true
                    text: dialog.texts.megabytes(dialog.updates.packageSize)
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 12
                }
            }

            UpdateNotes {
                Layout.fillWidth: true
                visible: dialog.hasRelease && lines.length > 0
                lines: dialog.texts.noteLines()
            }

            ColumnLayout {
                Layout.fillWidth: true
                visible: dialog.updateState === UpdateController.State.Downloading
                spacing: 6

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Baixando… a operação continua normal. %1 de %2")
                              .arg(dialog.texts.megabytes(dialog.updates.received))
                              .arg(dialog.texts.megabytes(dialog.updates.packageSize))
                    color: Theme.textButton
                    font.family: Theme.sans
                    font.pixelSize: 12
                }
                CloudProgressBar {
                    Layout.fillWidth: true
                    implicitHeight: 8
                    value: dialog.updates.packageSize > 0 ? dialog.updates.received / dialog.updates.packageSize : 0
                    Accessible.name: qsTr("Download da atualização: %1%").arg(dialog.texts.percent())
                }
            }

            UpdateNote {
                Layout.fillWidth: true
                visible: dialog.updateState === UpdateController.State.Ready
                tone: UpdateNote.Tone.Success
                text: qsTr("Baixada e conferida (assinatura do 4clip e SHA-256). Instala ao reiniciar ou quando você fechar o 4clip.")
            }
            UpdateNote {
                Layout.fillWidth: true
                visible: text.length > 0
                tone: UpdateNote.Tone.Danger
                text: dialog.texts.problem()
            }
            UpdateNote {
                Layout.fillWidth: true
                visible: dialog.hasRelease && text.length > 0
                tone: UpdateNote.Tone.Warning
                text: dialog.texts.block()
            }
            UpdateNote {
                Layout.fillWidth: true
                visible: dialog.hasRelease && (dialog.updates.onAir || dialog.updates.interruptedByLive)
                tone: UpdateNote.Tone.Warning
                text: dialog.texts.live()
            }
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.panelBorder }

        UpdateDialogActions {
            Layout.fillWidth: true
            Layout.preferredHeight: 64
            host: dialog
        }
    }
}
