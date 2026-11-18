import QtQuick
import QtQuick.Layouts

// Porta de um servidor da API: só aceita a faixa válida e aplica ao terminar a edição.
// Saiu do campo com um valor incompleto? Volta para a porta em uso. A porta de outro servidor
// é recusada pelo App.api; aqui só avisa enquanto o operador digita.
FormField {
    id: field

    property int port
    property int defaultPort
    // Portas dos outros servidores da API.
    required property list<int> otherPorts
    required property int minPort
    required property int maxPort
    property string accessibleName: qsTr("Porta")
    signal portEdited(int value)

    label: qsTr("Porta")
    readonly property bool clashes: input.acceptableInput && otherPorts.includes(Number(input.text))

    status: !input.acceptableInput ? qsTr("De %1 a %2").arg(minPort).arg(maxPort)
          : clashes ? qsTr("Já usada por outro servidor")
          : qsTr("Padrão %1").arg(defaultPort)
    statusIsWarning: !input.acceptableInput || clashes

    function restore() {
        input.text = Qt.binding(() => String(field.port))
    }

    TTextField {
        id: input
        Layout.fillWidth: true
        implicitHeight: 38
        mono: true
        text: String(field.port)
        validator: IntValidator { bottom: field.minPort; top: field.maxPort }
        inputMethodHints: Qt.ImhDigitsOnly
        Accessible.name: field.accessibleName
        onEditingFinished: {
            field.portEdited(Number(text))
            field.restore()
        }
        onActiveFocusChanged: {
            if (!activeFocus && !acceptableInput)
                field.restore()
        }
    }
}
