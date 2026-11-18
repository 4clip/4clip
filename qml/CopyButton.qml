import QtQuick

// Botão "Copiar": põe um texto na área de transferência e mostra "Copiado" por um instante.
// `textToCopy` é uma função, para o valor (ex.: o token) só ser lido no clique.
TButton {
    id: button

    property var textToCopy: () => ""
    // O que é copiado, para o leitor de tela ("Copiar endereço").
    property string what: ""
    property bool copied: false

    readonly property int feedbackMs: 2000

    text: copied ? qsTr("Copiado") : qsTr("Copiar")
    Accessible.name: what.length > 0 ? qsTr("Copiar %1").arg(what) : text

    onClicked: {
        // Um TextEdit invisível copia pela área de transferência do sistema sem C++ extra.
        proxy.text = textToCopy()
        proxy.selectAll()
        proxy.copy()
        proxy.text = ""
        copied = true
        reset.restart()
    }

    TextEdit {
        id: proxy
        visible: false
    }
    Timer {
        id: reset
        interval: button.feedbackMs
        onTriggered: button.copied = false
    }
}
