pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Confirmação de "Instalar de arquivo…": nome, versão, desenvolvedor, permissões e assinatura
// do pacote (PackagePreview no C++). Quem decide se pode instalar é o controlador.
Popup {
    id: dialog

    property url file
    property var preview: ({})
    readonly property bool valid: preview.valid === true
    readonly property bool signedPackage: preview.signature === "signed"

    function show(selected: url) {
        file = selected
        preview = App.externalPlugins.inspectFile(selected)
        open()
    }

    modal: true
    dim: true
    padding: 20
    width: Math.min(520, (parent ? parent.width : 520) - 48)
    anchors.centerIn: Overlay.overlay
    closePolicy: Popup.CloseOnEscape

    ModalTracker { watched: dialog }
    Overlay.modal: Rectangle { color: "#99000000" }

    background: Rectangle {
        radius: Theme.radiusWindow
        color: Theme.panel
        border.color: Theme.panelBorder
    }

    contentItem: ColumnLayout {
        spacing: 12

        Text {
            Layout.fillWidth: true
            text: !dialog.valid ? qsTr("Pacote inválido")
                 : dialog.preview.update ? qsTr("Atualizar %1 para a versão %2?").arg(dialog.preview.name).arg(dialog.preview.version)
                 : qsTr("Instalar %1?").arg(dialog.preview.name)
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 17
            font.weight: Font.DemiBold
            wrapMode: Text.WordWrap
        }
        Text {
            Layout.fillWidth: true
            visible: dialog.valid
            text: qsTr("%1 · versão %2 · %3").arg(dialog.preview.id ?? "").arg(dialog.preview.version ?? "").arg(dialog.preview.vendor ?? "")
            color: Theme.textTertiary
            font.family: Theme.mono
            font.pixelSize: 12
            elide: Text.ElideRight
        }
        Text {
            Layout.fillWidth: true
            visible: dialog.valid
            text: dialog.preview.description ?? ""
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 13
            wrapMode: Text.WordWrap
        }
        PluginPermissionList {
            Layout.fillWidth: true
            visible: dialog.valid
            permissions: dialog.preview.permissions ?? []
        }
        Text {
            Layout.fillWidth: true
            visible: dialog.valid
            text: dialog.signedPackage ? qsTr("Assinado pela loja. O Take conferiu a assinatura.")
                                       : qsTr("Atenção: este pacote não tem a assinatura da loja. Ele não passou pela revisão e pode fazer qualquer coisa que um programa faz neste computador.")
            color: dialog.signedPackage ? Theme.textSecondary : Theme.warningText
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
        Text {
            Layout.fillWidth: true
            visible: (dialog.preview.refusal ?? "").length > 0
            text: dialog.preview.refusal ?? ""
            color: Theme.dangerText
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 6
            spacing: 8

            Item {
                Layout.fillWidth: true
            }
            TButton {
                text: qsTr("Cancelar")
                onClicked: dialog.close()
            }
            TButton {
                visible: dialog.preview.canInstall === true
                text: dialog.preview.update ? qsTr("Atualizar") : qsTr("Instalar")
                fill: Theme.primary
                ink: "#FFFFFF"
                onClicked: {
                    App.externalPlugins.installFile(dialog.file)
                    dialog.close()
                }
            }
        }
    }
}
