import QtQuick
import QtQuick.Layouts

// Permissão do microfone no popover do canal (macOS). Antes de perguntar: avisa e oferece
// "Permitir". Negada: diz que não tem permissão e abre os ajustes do sistema. O canal pode ser
// criado mesmo assim; ele fica "Sem permissão" até o operador liberar.
ColumnLayout {
    id: notice

    // MicrophoneAccess::Status: 0 = ainda não perguntou, 1 = deixou, 2 = negou.
    property int permission: 1

    readonly property bool undetermined: permission === 0
    readonly property bool denied: permission === 2

    visible: undetermined || denied
    spacing: 6

    WarningNote {
        Layout.fillWidth: true
        text: notice.denied ? qsTr("O 4clip não tem permissão para usar o microfone.")
                            : qsTr("Para ouvir os aparelhos, o 4clip vai pedir acesso ao microfone.")
    }
    TButton {
        Layout.alignment: Qt.AlignRight
        implicitHeight: 36
        textSize: 12
        text: notice.denied ? qsTr("Abrir Ajustes do Sistema") : qsTr("Permitir")
        onClicked: notice.denied ? App.audioInputs.openPermissionSettings() : App.audioInputs.requestPermission()
    }
}
