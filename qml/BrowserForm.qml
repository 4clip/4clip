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

    // Só nas propriedades (input já adicionado): recarregar sem cache, no ar ou não, e o modo
    // Interagir (a página grande numa janela própria, com mouse e teclado; Esc sai).
    RowLayout {
        visible: root.form.inputId >= 0
        spacing: 8

        TButton {
            text: qsTr("Recarregar página")
            onClicked: App.browser.reload(root.form.inputId)
        }
        // Some sem página de verdade (motor simulado); o begin confere a regra de novo. Só fica
        // ativo com a opção ligada e o formulário sem problema, que é quando o rascunho pode ser
        // aplicado: sem isso o begin recusaria e o botão não faria nada.
        TButton {
            visible: App.browserInteraction.available
            enabled: root.form.setting("interact", false) && root.form.problem.length === 0
            text: qsTr("Interagir")
            Accessible.description: enabled ? qsTr("Abre a página grande para clicar, rolar e digitar nela.")
                                            : qsTr("Ligue Permitir interação e corrija o formulário para usar.")
            // As propriedades valem meio segundo depois da última edição: a opção recém-ligada
            // é aplicada antes de entrar no modo.
            onClicked: {
                App.inputLibrary.update(root.form.inputId, root.form.draft)
                App.browserInteraction.begin(root.form.inputId)
            }
        }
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
        // Liga o mouse e o teclado na prévia do "Adicionar input" e o botão Interagir das
        // propriedades (BrowserInteractionController). Não recria a página no ar. Sem motor de
        // vídeo (build sem libobs) não há página: a opção só fica gravada no preset, e a dica diz.
        TSwitchRow {
            Layout.fillWidth: true
            title: qsTr("Permitir interação")
            info: !App.browserInteraction.available
                  ? qsTr("Fica gravado no preset, mas a página só recebe cliques com o motor de vídeo, que não está ativo agora.")
                  : root.form.inputId >= 0
                    ? qsTr("Use o botão Interagir, acima, para clicar, rolar e digitar na página.")
                    : qsTr("Clique, role e digite na página direto pelo preview deste input. Depois de adicionar, use o botão Interagir.")
            checked: root.form.setting("interact", false)
            onToggled: on => root.form.setSetting("interact", on)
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
