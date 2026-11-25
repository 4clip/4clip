pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Sob a prévia do "Adicionar input" quando o tipo é Navegador (AddBrowser.dc.html): recarregar
// a página da prévia e o resumo do rascunho (tipo, tamanho, quadros, áudio).
ColumnLayout {
    id: root

    property InputDraftState form

    spacing: 12

    RowLayout {
        Layout.fillWidth: true
        spacing: 6

        TButton {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            implicitHeight: 36
            textSize: 12
            text: qsTr("Recarregar página")
            enabled: App.draftPreview.status === DraftPreviewController.Showing
            // O foco sai do campo antes: o CSS ainda por entregar entra na página recarregada.
            onClicked: {
                forceActiveFocus()
                App.draftPreview.reload()
            }
        }
        // Desligado de propósito: o obs-browser do OBS.app não abre as ferramentas do Chromium
        // numa fonte de navegador. O único caminho seria a depuração remota do CEF
        // (--remote-debugging-port nos argumentos do obs_set_cmdline_args), que só vale ao
        // iniciar o CEF e fica aberta até fechar o 4clip, para qualquer programa do computador,
        // com controle total das páginas: não dá para abrir só enquanto o operador pede.
        TButton {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            implicitHeight: 36
            textSize: 12
            enabled: false
            text: qsTr("Ferramentas (F12)")
        }
    }

    ColumnLayout {
        Layout.fillWidth: true
        spacing: 6

        Repeater {
            model: [
                { key: qsTr("Tipo"), value: qsTr("Navegador") },
                { key: qsTr("Tamanho"), value: "%1×%2".arg(root.form.setting("width", 1920)).arg(root.form.setting("height", 1080)) },
                { key: qsTr("Quadros"), value: qsTr("%1 fps").arg(root.form.setting("fps", 30)) },
                { key: qsTr("Áudio"), value: root.form.setting("pageAudio", false) ? qsTr("Da página") : qsTr("Desligado") }
            ]

            delegate: Item {
                id: row

                required property var modelData

                Layout.fillWidth: true
                implicitHeight: key.implicitHeight

                Text {
                    id: key
                    text: row.modelData.key
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 12
                }
                Text {
                    anchors.right: parent.right
                    text: row.modelData.value
                    color: Theme.text
                    font.family: Theme.mono
                    font.pixelSize: 12
                }
            }
        }
    }
}
