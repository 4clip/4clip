pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts

// Tela de presets (design/mockup/PresetsHome): começar um preset novo, de um modelo ou
// abrir um salvo. Aparece ao iniciar quando nenhum preset abriu sozinho.
Popup {
    id: home

    property string selectedPath: ""
    property string query: ""
    property string sortKey: "recent"
    readonly property var visiblePresets: sorted(App.presets.recent.filter(
                                                     preset => preset.name.toLowerCase().indexOf(query.toLowerCase()) >= 0))
    readonly property var selected: App.presets.recent.find(preset => preset.path === selectedPath) || null

    modal: true
    dim: true
    padding: 0
    anchors.centerIn: Overlay.overlay
    width: Math.min(1280, (parent ? parent.width : 1280) - 48)
    height: Math.min(820, (parent ? parent.height : 820) - 48)
    closePolicy: Popup.CloseOnEscape

    onOpened: {
        query = ""
        const list = App.presets.recent
        selectedPath = list.length > 0 ? list[0].path : ""
    }

    function sorted(list) {
        const copy = list.slice()
        if (sortKey === "name")
            copy.sort((a, b) => a.name.localeCompare(b.name))
        else if (sortKey === "inputs")
            copy.sort((a, b) => b.inputs - a.inputs)
        return copy
    }

    function openPath(path) {
        if (App.presets.openPreset(path))
            close()
    }

    // "Localizar…" já com o arquivo escolhido, no preset selecionado (capturas: --open=presets-locate).
    function locate(missingFile, chosenUrl) {
        if (!selected && App.presets.recent.length > 0)
            selectedPath = App.presets.recent[0].path
        footer.apply(missingFile, chosenUrl)
    }

    // "Criar meu evento" (fim do tour): a tela abre com o foco em "Novo preset vazio".
    function openForNew() {
        open()
        Qt.callLater(start.focusNew)
    }

    function startFrom(key) {
        App.presets.newFromTemplate(key)
        close()
    }

    // Capturas: --open=template:<chave> cria o preset novo desse modelo (ex.: --open=template:church).
    Component.onCompleted: {
        const prefix = "--open=template:"
        const argument = Qt.application.arguments.find(value => value.startsWith(prefix))
        if (argument !== undefined)
            Qt.callLater(startFrom, argument.substring(prefix.length))
    }

    ModalTracker { watched: home }
    Overlay.modal: Rectangle { color: Theme.scrimStrong }

    FileDialog {
        id: filePicker
        title: qsTr("Abrir preset")
        nameFilters: [qsTr("Preset do 4clip (*.4clip *.airo)")]
        onAccepted: home.openPath(App.presets.localPath(selectedFile))
    }

    background: Rectangle {
        radius: Theme.radiusWindow
        color: Theme.window
        border.color: Theme.panelBorder
    }

    contentItem: ColumnLayout {
        spacing: 0

        DialogHeader {
            Layout.fillWidth: true
            title: qsTr("Presets")
            subtitle: qsTr("Escolha o evento de hoje ou comece um novo")
            onCloseRequested: home.close()
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.panelBorder }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            PresetsStart {
                id: start
                Layout.preferredWidth: 300
                Layout.fillHeight: true
                onOpenFileRequested: filePicker.open()
                onTemplateChosen: key => home.startFrom(key)
                onTourRequested: App.tour.start()
            }

            Rectangle { Layout.preferredWidth: 1; Layout.fillHeight: true; color: Theme.panelBorder }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 0

                RowLayout {
                    Layout.fillWidth: true
                    Layout.margins: 24
                    Layout.bottomMargin: 16
                    spacing: 12

                    Text {
                        text: qsTr("Abrir preset")
                        color: Theme.text
                        font.family: Theme.sans
                        font.pixelSize: 16
                        font.weight: Font.DemiBold
                    }
                    TTextField {
                        Layout.fillWidth: true
                        placeholderText: qsTr("Buscar preset")
                        onTextEdited: home.query = text
                    }
                    TComboBox {
                        Layout.preferredWidth: 200
                        model: [{ id: "recent", name: qsTr("Aberto recentemente") },
                                { id: "name", name: qsTr("Nome (A–Z)") },
                                { id: "inputs", name: qsTr("Mais inputs") }]
                        Accessible.name: qsTr("Ordenar por")
                        onActivated: home.sortKey = currentValue
                    }
                }

                GridView {
                    id: grid
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.leftMargin: 24
                    Layout.rightMargin: 8
                    clip: true
                    cellWidth: Math.floor((width - 16) / 3)
                    cellHeight: 250
                    model: home.visiblePresets
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar {}

                    delegate: Item {
                        id: cell
                        required property var modelData
                        width: grid.cellWidth
                        height: grid.cellHeight

                        PresetCard {
                            anchors.fill: parent
                            anchors.rightMargin: 16
                            anchors.bottomMargin: 16
                            preset: cell.modelData
                            selected: cell.modelData.path === home.selectedPath
                            onChosen: home.selectedPath = cell.modelData.path
                            onOpenRequested: home.openPath(cell.modelData.path)
                        }
                    }

                    Text {
                        anchors.centerIn: parent
                        width: parent.width - 48
                        visible: grid.count === 0
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        text: home.query.length > 0
                              ? qsTr("Nenhum preset com “%1”. Tente outro nome ou use “Abrir arquivo…”.").arg(home.query)
                              : qsTr("Nenhum preset salvo ainda. Comece por um modelo ao lado e use “Salvar preset” no topo.")
                        color: Theme.textSecondary
                        font.family: Theme.sans
                        font.pixelSize: 13
                    }
                }

                PresetsFooter {
                    id: footer
                    Layout.fillWidth: true
                    preset: home.selected
                    onOpenRequested: home.openPath(home.selectedPath)
                }
            }
        }
    }
}
