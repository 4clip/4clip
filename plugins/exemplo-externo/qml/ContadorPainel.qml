import QtQuick
import QtQuick.Layouts
import FourclipUi

// O painel do contador de exemplo, usado pela página de configuração e pela aba do input.
// Só fala com o `controller` (réplica do CounterController que roda no processo do plugin).
ColumnLayout {
    id: painel

    property var controller

    spacing: 8

    Text {
        Layout.fillWidth: true
        text: painel.controller ? qsTr("Contagem atual: %1").arg(painel.controller.count)
                                : qsTr("O plugin está iniciando.")
        color: Theme.text
        font.family: Theme.sans
        font.pixelSize: 13
        wrapMode: Text.WordWrap
    }
    TButton {
        text: qsTr("Zerar")
        enabled: painel.controller !== null && painel.controller !== undefined && painel.controller.count > 0
        onClicked: painel.controller.reset()
    }
}
