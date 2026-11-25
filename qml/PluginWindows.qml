pragma ComponentBehavior: Bound

import QtQuick

// Janelas próprias dos plugins ativos (ex.: a janela Hinário). Cada uma recebe o objeto de
// controle do plugin e decide sozinha quando aparece; não é modal.
Instantiator {
    id: windows

    // Janela principal: as janelas dos plugins ficam presas a ela (fechar o 4clip fecha todas).
    property var hostWindow
    model: App.plugins.windows

    delegate: Loader {
        required property var modelData

        Component.onCompleted: setSource(modelData.url, { controller: App.plugins.controller(modelData.plugin),
                                                          hostWindow: windows.hostWindow })
    }
}
