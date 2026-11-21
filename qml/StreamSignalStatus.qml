import QtQuick
import QtQuick.Layouts

// Painel de propriedades de um input Stream: o sinal agora e "Reconectar" (refaz a conexão;
// é o jeito de voltar quando "Reconectar sozinho" está desligado, ou de conferir de novo uma
// porta que estava em uso por outro programa, ou de uma rede de "Escutar em" que voltou).
RowLayout {
    id: root

    property int inputId: -1
    property bool listener: false
    property int port: 0
    property string url
    property bool reconnect: true
    property int signalState: InputSignal.None

    spacing: 10

    function refresh() {
        signalState = App.inputs.signalOf(inputId)
    }
    onInputIdChanged: refresh()
    Component.onCompleted: refresh()

    // Só o papel do sinal interessa: o tempo de um vídeo tocando noutro input muda várias vezes
    // por segundo e não deve refazer nada aqui.
    Connections {
        target: App.inputs
        function onDataChanged(topLeft, bottomRight, roles) {
            if (roles.length === 0 || roles.indexOf(InputModel.SignalRole) >= 0)
                root.refresh()
        }
        function onModelReset() { root.refresh() }
        function onRowsRemoved() { root.refresh() }
    }

    InputSignalBadge {
        signalState: root.signalState
    }

    Text {
        Layout.fillWidth: true
        text: root.signalState === InputSignal.Live ? qsTr("Recebendo sinal.")
            : root.signalState === InputSignal.PortInUse
              ? qsTr("A porta %1 está em uso por outro programa. Feche-o ou escolha outra porta.").arg(root.port)
            : root.signalState === InputSignal.AddressMissing
              ? qsTr("O endereço %1 não está em nenhuma rede deste computador. Escolha outra opção em “Escutar em”.")
                .arg(StreamUrls.listenHostOf(root.url))
            : root.signalState === InputSignal.Lost
              ? (root.reconnect ? qsTr("O sinal caiu. Tentando de novo…") : qsTr("O sinal caiu."))
            : root.listener ? qsTr("Aguardando conexão na porta %1.").arg(root.port)
            : qsTr("Conectando…")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    TButton {
        implicitHeight: 36
        text: qsTr("Reconectar")
        Accessible.name: qsTr("Reconectar o stream")
        onClicked: App.inputLibrary.reconnect(root.inputId)
    }
}
