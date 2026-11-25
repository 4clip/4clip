import QtQuick

// O diálogo da atualização da janela principal (fica na barra superior, junto do aviso) e o
// "Reiniciar e instalar": fecha a janela pelo caminho normal (com a confirmação de fechar com
// algo no ar) e o App.updates instala ao sair. Captura: --open=updates abre o diálogo.
Item {
    id: host

    function open() {
        dialog.open()
    }
    // "Procurar atualizações…" (menu): procura e mostra o resultado no diálogo.
    function checkAndOpen() {
        dialog.checkAndOpen()
    }

    UpdateDialog { id: dialog }

    Connections {
        target: App.updates
        function onQuitRequested() {
            dialog.close()
            host.Window.window.close()
        }
    }

    Component.onCompleted: {
        if (Qt.application.arguments.indexOf("--open=updates") >= 0)
            dialog.open()
    }
}
