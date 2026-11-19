import QtQuick
import QtQuick.Layouts

// Endereço da página do input Navegador. Ao adicionar, vai ao rascunho a cada letra: o aviso
// (vazio, um [PORTA] por trocar, esquema que não é http/https/file, vindo do C++ no `problem`) e
// o botão "Adicionar input" acompanham o que está escrito, e a prévia só abre depois da pausa
// (debounce do DraftPreviewController). Nas propriedades, com o input talvez no ar, vale ao
// terminar de digitar (Enter, sair do campo ou "Carregar"): cada pausa não recarrega a página.
FormSection {
    id: root

    property InputDraftState form
    readonly property string url: form.setting("url", "")

    title: qsTr("Endereço da página (URL)")
    info: qsTr("Páginas deste computador usam http://localhost. Troque [PORTA] pelo número mostrado no app que gera o overlay. Um arquivo .html deste computador também vale (file://).")

    function commit() {
        if (field.text.trim() !== url)
            form.setSetting("url", field.text.trim())
    }

    // Mostra o começo do endereço (esquema e servidor), não o fim. O que veio do próprio campo
    // não volta para ele (o cursor ficaria no começo a cada letra).
    function show() {
        if (field.text.trim() === url)
            return
        field.text = url
        field.cursorPosition = 0
    }

    onUrlChanged: show()
    Component.onCompleted: show()

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        TTextField {
            id: field
            Layout.fillWidth: true
            implicitHeight: 40
            mono: true
            placeholderText: "https://"
            inputMethodHints: Qt.ImhUrlCharactersOnly | Qt.ImhNoAutoUppercase
            Accessible.name: qsTr("Endereço da página")
            onEditingFinished: root.commit()
            onTextEdited: {
                if (root.form.inputId < 0)
                    root.commit()
            }
        }
        TButton {
            implicitHeight: 40
            text: root.form.inputId >= 0 ? qsTr("Carregar") : qsTr("Carregar no preview")
            onClicked: root.commit()
        }
    }
}
