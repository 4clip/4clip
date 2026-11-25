import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts

// Diálogo "Salvar preset" (casca C do design/STYLE.md, 720×620): nome, pasta, descrição,
// o que o preset guarda, empacotar mídias (cópia com progresso) e salvamento automático.
Popup {
    id: dialog

    property string folder: ""
    readonly property string name: nameField.text.trim()
    readonly property string targetPath: App.presets.suggestedPath(folder, name.length > 0 ? name : App.projectName)
    readonly property bool replaces: targetPath !== App.presets.currentPath && App.presets.exists(targetPath)
    property bool pack: false
    // Contagem e tamanhos das mídias: relidos ao abrir e quando o destino muda.
    property var packInfo: ({})
    onTargetPathChanged: refreshPack()
    function refreshPack() { packInfo = App.mediaPack.info(targetPath) }

    modal: true
    dim: true
    padding: 0
    anchors.centerIn: Overlay.overlay
    width: Math.min(720, (parent ? parent.width : 720) - 48)
    height: Math.min(620, (parent ? parent.height : 620) - 48)
    // Enquanto copia, só o "Cancelar cópia" fecha o caminho.
    closePolicy: App.mediaPack.busy ? Popup.NoAutoClose : Popup.CloseOnEscape

    function openForCurrent() {
        const current = App.presets.currentPath
        folder = current.length > 0 ? current.substring(0, current.lastIndexOf("/")) : App.presets.defaultFolder
        nameField.text = App.projectName
        descriptionField.text = App.projectDescription
        contents.load(App.presets.parts)
        pack = false
        refreshPack()
        open()
    }

    // As partes escolhidas só passam a valer se o arquivo for gravado (regra no C++).
    function saveTo(path) {
        if (pack)
            App.mediaPack.saveAs(path, name, descriptionField.text, contents.parts)
        else if (App.presets.saveAs(path, name, descriptionField.text, contents.parts))
            close()
    }

    Connections {
        target: App.mediaPack
        function onFinished(saved) {
            if (saved)
                dialog.close()
        }
    }

    ModalTracker { watched: dialog }
    Overlay.modal: Rectangle { color: Theme.scrim }

    FolderDialog {
        id: folderPicker
        title: qsTr("Pasta do preset")
        onAccepted: dialog.folder = App.presets.localPath(selectedFolder)
    }

    FileDialog {
        id: saveAsPicker
        title: qsTr("Salvar preset como")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "4clip"
        nameFilters: [qsTr("Preset do 4clip (*.4clip)")]
        onAccepted: dialog.saveTo(App.presets.localPath(selectedFile))
    }

    background: Rectangle {
        radius: Theme.radiusWindow
        color: Theme.panel
        border.color: Theme.panelBorder
    }

    contentItem: ColumnLayout {
        spacing: 0

        DialogHeader {
            Layout.fillWidth: true
            title: qsTr("Salvar preset")
            subtitle: qsTr("Guarda inputs, abas e configurações para usar no próximo evento")
            enabled: !App.mediaPack.busy
            onCloseRequested: dialog.close()
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.panelBorder }

        Flickable {
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentHeight: form.implicitHeight + 40
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {}

            ColumnLayout {
                id: form
                x: 20
                y: 20
                width: parent.width - 40
                spacing: 18
                // Enquanto copia, nome, pasta e descrição ficam como estavam ao clicar Salvar.
                enabled: !App.mediaPack.busy

                FormField {
                    Layout.fillWidth: true
                    label: qsTr("Nome do preset")
                    TTextField { id: nameField; Layout.fillWidth: true }
                }

                FormField {
                    Layout.fillWidth: true
                    label: qsTr("Pasta")
                    statusIsWarning: true
                    status: dialog.replaces ? qsTr("Já existe um preset com esse nome nesta pasta. Salvar vai substituí-lo.") : ""

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        TTextField {
                            Layout.fillWidth: true
                            readOnly: true
                            mono: true
                            text: dialog.folder
                            Accessible.name: qsTr("Pasta do preset")
                        }
                        TButton {
                            implicitHeight: 36
                            text: qsTr("Escolher…")
                            onClicked: folderPicker.open()
                        }
                    }
                }

                FormField {
                    Layout.fillWidth: true
                    label: qsTr("Descrição (opcional)")
                    TTextField {
                        id: descriptionField
                        Layout.fillWidth: true
                        placeholderText: qsTr("Ex.: 3 câmeras, transmite no YouTube")
                    }
                }

                PresetContents {
                    id: contents
                    Layout.fillWidth: true
                }

                MediaPackRow {
                    Layout.fillWidth: true
                    pack: dialog.packInfo
                    checked: dialog.pack
                    onToggled: on => dialog.pack = on
                }

                TSwitchRow {
                    Layout.fillWidth: true
                    title: qsTr("Salvar automaticamente a cada 5 min")
                    info: qsTr("Se o computador desligar no meio do evento, você perde no máximo 5 minutos de ajustes.")
                    checked: App.presets.autosave
                    onToggled: on => App.presets.autosave = on
                }
            }
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.panelBorder }

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 64
            Layout.leftMargin: 20
            Layout.rightMargin: 16
            spacing: 10

            MediaPackProgress {
                Layout.fillWidth: true
                visible: App.mediaPack.busy
            }

            Text {
                Layout.fillWidth: true
                visible: !App.mediaPack.busy
                // Como no mockup: "Culto.4clip", ou "Culto (pasta com mídias)" empacotando.
                text: dialog.pack ? qsTr("%1 (pasta com mídias)").arg(dialog.targetPath.split("/").pop().replace(/\.4clip$/, ""))
                                  : dialog.targetPath.split("/").pop()
                color: Theme.textSecondary
                font.family: Theme.mono
                font.pixelSize: 12
                elide: Text.ElideMiddle
            }
            TButton {
                visible: !App.mediaPack.busy
                text: qsTr("Cancelar")
                onClicked: dialog.close()
            }
            TButton {
                visible: !App.mediaPack.busy
                text: qsTr("Salvar como…")
                onClicked: saveAsPicker.open()
            }
            TButton {
                visible: !App.mediaPack.busy
                enabled: !(dialog.pack && dialog.packInfo.files > 0 && !dialog.packInfo.enoughSpace)
                text: qsTr("Salvar")
                fill: Theme.primary
                stroke: Theme.primary
                ink: Theme.textOnPrimary
                onClicked: dialog.saveTo(dialog.targetPath)
            }
        }
    }
}
