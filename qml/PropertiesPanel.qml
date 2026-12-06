pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Painel de propriedades de um input (botão direito ou "⋯" no cartão).
// As mudanças valem ao vivo, como no vMix: são aplicadas meio segundo depois da última
// edição, se passarem na validação. Remover pede confirmação.
Drawer {
    id: panel

    property int inputId: -1
    property bool confirmingRemoval: false

    edge: Qt.RightEdge
    width: 460
    height: parent ? parent.height : 800
    modal: false
    padding: 0

    // Chaves das abas, na ordem da barra (para --open=properties:<id>:<aba>).
    readonly property var tabKeys: ["geral", "imagem", "posicao", "audio", "camadas", "gatilhos"]

    function openFor(id, tabKey) {
        if (tabKey !== undefined && tabKeys.indexOf(tabKey) >= 0)
            tabs.currentIndex = tabKeys.indexOf(tabKey)
        inputId = id
        confirmingRemoval = false
        editing.inputId = id
        editing.draft = App.inputLibrary.draftFor(id)
        if (editing.kind === InputKind.Camera)
            App.inputLibrary.cameras.refresh() // em segundo plano: placa ligada agora aparece na lista
        open()
    }

    InputDraftState { id: editing }
    ModalTracker { watched: panel }

    // Modo Interagir de um input Navegador (botão "Interagir" do BrowserForm). Quem abre e fecha
    // é App.browserInteraction.input; o Drawer fechado mantém os filhos, então a janela continua
    // aberta se o painel fechar. Fica aqui, e não em Main.qml, só para não crescer aquele arquivo.
    Loader {
        active: App.browserInteraction.input >= 0
        sourceComponent: BrowserInteractWindow {}
    }

    Timer {
        id: applyLater
        interval: 500
        onTriggered: {
            if (panel.inputId >= 0 && editing.problem.length === 0)
                App.inputLibrary.update(panel.inputId, editing.draft)
        }
    }

    Connections {
        target: editing
        function onDraftChanged() {
            if (panel.opened)
                applyLater.restart()
        }
    }

    // Se o input for removido por outro caminho, o painel fecha.
    Connections {
        target: App.inputs
        function onCountChanged() {
            if (panel.inputId >= 0 && Object.keys(App.inputs.get(panel.inputId)).length === 0)
                panel.close()
        }
    }

    background: Rectangle {
        color: Theme.panel
        Rectangle { width: 1; height: parent.height; color: Theme.panelBorder }
    }

    contentItem: ColumnLayout {
        spacing: 0

        // Cabeçalho: miniatura, nome e tipo
        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 16
            spacing: 12

            Rectangle {
                Layout.preferredWidth: 96
                Layout.preferredHeight: 54
                radius: 6
                color: Theme.video
                border.color: Theme.panelBorder
                clip: true

                VideoView {
                    anchors.fill: parent
                    anchors.margins: 1
                    visible: !App.thumbnails.available
                    inputId: panel.inputId
                    compact: true
                }
                ThumbnailView {
                    anchors.fill: parent
                    anchors.margins: 1
                    host: App.thumbnails
                    target: VideoTarget.Input
                    inputId: panel.inputId
                    visible: panel.opened
                }
            }

            Column {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    width: parent.width
                    text: editing.value("name", "")
                    color: Theme.text
                    font.family: Theme.sans
                    font.pixelSize: 15
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }
                Text {
                    width: parent.width
                    text: App.inputs.get(panel.inputId).detail || ""
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 12
                    elide: Text.ElideRight
                }
            }

            TButton {
                implicitWidth: 36
                implicitHeight: 36
                leftPadding: 0
                rightPadding: 0
                text: "×"
                textSize: 18
                Accessible.name: qsTr("Fechar propriedades")
                onClicked: panel.close()
            }
        }

        TTabBar {
            id: tabs
            Layout.fillWidth: true
            Layout.leftMargin: 16
            Layout.rightMargin: 16
            Layout.bottomMargin: 12
            labels: [qsTr("Geral"), qsTr("Imagem"), qsTr("Posição"), qsTr("Áudio"), qsTr("Camadas"), qsTr("Gatilhos")]
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.panelBorder }

        Flickable {
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentHeight: body.height + 32
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {}

            Loader {
                id: body
                x: 16
                y: 16
                width: parent.width - 32
                sourceComponent: [generalTab, imageTab, positionTab, audioTab, layersTab, triggersTab][tabs.currentIndex]
            }
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.panelBorder }

        // Rodapé: estado e ações
        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 64
            Layout.leftMargin: 16
            Layout.rightMargin: 16
            spacing: 8

            Text {
                Layout.fillWidth: true
                text: editing.problem.length > 0 ? editing.problem : qsTr("Alterações aplicadas ao vivo")
                color: editing.problem.length > 0 ? Theme.warning : Theme.success
                font.family: Theme.sans
                font.pixelSize: 12
                elide: Text.ElideRight
            }

            TButton {
                visible: !panel.confirmingRemoval
                text: qsTr("Duplicar")
                onClicked: {
                    const copy = App.inputLibrary.duplicate(panel.inputId)
                    if (copy >= 0)
                        panel.openFor(copy)
                }
            }

            TButton {
                text: panel.confirmingRemoval ? qsTr("Confirmar remoção") : qsTr("Remover")
                fill: Theme.dangerBg
                stroke: panel.confirmingRemoval ? Theme.program : Theme.dangerBorder
                ink: Theme.dangerText
                onClicked: {
                    if (!panel.confirmingRemoval) {
                        panel.confirmingRemoval = true
                        return
                    }
                    App.inputLibrary.remove(panel.inputId)
                    panel.close()
                }
            }
        }
    }

    Component {
        id: generalTab

        ColumnLayout {
            spacing: 20

            InputMissingFiles {
                Layout.fillWidth: true
                inputId: panel.inputId
                active: panel.opened
                onRelocated: editing.draft = App.inputLibrary.draftFor(panel.inputId)
            }

            FormSection {
                Layout.fillWidth: true
                title: qsTr("Geral")

                FormField {
                    Layout.fillWidth: true
                    label: qsTr("Nome do input")
                    TTextField {
                        Layout.fillWidth: true
                        text: editing.value("name", "")
                        onTextEdited: editing.set("name", text)
                    }
                }

                FormField {
                    Layout.fillWidth: true
                    label: qsTr("Abas")
                    info: qsTr("Um input pode estar em várias abas.")

                    GroupChips {
                        Layout.fillWidth: true
                        form: editing
                    }
                }
            }

            InputForm {
                Layout.fillWidth: true
                form: editing
            }

            InputTransitionField {
                Layout.fillWidth: true
                form: editing
            }
        }
    }

    Component { id: imageTab; ImageTab { form: editing } }
    Component { id: positionTab; PositionTab { form: editing } }
    Component { id: audioTab; AudioTab { form: editing } }
    Component { id: layersTab; LayersTab { form: editing } }
    Component { id: triggersTab; TriggersTab { form: editing } }
}
