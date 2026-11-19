import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Formulário do input Navegador (AddBrowser.dc.html): atalhos prontos (só ao adicionar),
// endereço, tamanho e quadros, comportamento e CSS. As regras (endereço válido, limites) ficam
// no C++ (BrowserUrl, BrowserSource); no painel de propriedades, "Recarregar página".
ColumnLayout {
    id: root

    property InputDraftState form

    spacing: 22

    // Só nas propriedades (input já adicionado): recarrega sem cache, no ar ou não.
    TButton {
        visible: root.form.inputId >= 0
        text: qsTr("Recarregar página")
        onClicked: App.browser.reload(root.form.inputId)
    }

    BrowserShortcuts {
        visible: root.form.inputId < 0
        Layout.fillWidth: true
        form: root.form
    }

    BrowserUrlField {
        Layout.fillWidth: true
        form: root.form
    }

    BrowserSizeFields {
        Layout.fillWidth: true
        form: root.form
    }

    FormSection {
        Layout.fillWidth: true
        title: qsTr("Comportamento")

        TSwitchRow {
            Layout.fillWidth: true
            title: qsTr("Fundo transparente")
            info: qsTr("Mostra só o conteúdo da página, sem o fundo branco. Bom para overlays por cima da câmera.")
            checked: root.form.setting("transparent", true)
            onToggled: on => root.form.setSetting("transparent", on)
        }
        TSwitchRow {
            Layout.fillWidth: true
            title: qsTr("Áudio da página")
            info: qsTr("Envia o som da página para o program; o volume fica na aba Áudio. Desligado evita surpresas.")
            checked: root.form.setting("pageAudio", false)
            onToggled: on => root.form.setSetting("pageAudio", on)
        }
        // TODO(etapa 3, interação): clique e teclado na página pelo preview (o "Interagir" do
        // OBS); o obs-browser já recebe os eventos, falta levar o mouse da VideoSurface até ele.
        TSwitchRow {
            Layout.fillWidth: true
            enabled: false
            title: qsTr("Permitir interação")
            info: qsTr("Em breve: clicar e rolar a página direto pelo preview deste input.")
            checked: false
        }
        TSwitchRow {
            Layout.fillWidth: true
            title: qsTr("Recarregar ao entrar no ar")
            info: qsTr("Reinicia animações e contadores sempre que o input vai ao ar.")
            checked: root.form.setting("reloadOnAir", false)
            onToggled: on => root.form.setSetting("reloadOnAir", on)
        }
        TSwitchRow {
            Layout.fillWidth: true
            title: qsTr("Pausar quando fora do ar")
            info: qsTr("Economiza CPU enquanto o input não está em preview nem program: a página fecha e abre de novo quando ele volta. Enquanto isso, o cartão fica sem imagem.")
            checked: root.form.setting("stopOffAir", false)
            onToggled: on => root.form.setSetting("stopOffAir", on)
        }
    }

    FormSection {
        Layout.fillWidth: true
        title: qsTr("CSS personalizado (opcional)")
        info: qsTr("Aplicado por cima da página. Útil para esconder elementos, trocar fonte ou deixar o fundo transparente. Vale ao sair do campo.")

        TextArea {
            id: css
            Layout.fillWidth: true
            Layout.preferredHeight: 110
            text: root.form.setting("css", "")
            placeholderText: "body { background-color: rgba(0, 0, 0, 0); }"
            placeholderTextColor: Theme.textTertiary
            color: Theme.text
            font.family: Theme.mono
            font.pixelSize: 12
            wrapMode: TextEdit.Wrap
            selectByMouse: true
            selectionColor: Theme.accent
            Accessible.name: qsTr("CSS personalizado")
            onEditingFinished: {
                if (text !== root.form.setting("css", ""))
                    root.form.setSetting("css", text)
            }
            background: Rectangle {
                radius: 7
                color: Theme.field
                border.color: css.activeFocus ? Theme.accentText : Theme.fieldBorder
                border.width: css.activeFocus ? 2 : 1
            }
        }
    }
}
