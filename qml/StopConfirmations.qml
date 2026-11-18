import QtQuick

// Parar o que está gravando ou no ar pede confirmação (botões do rodapé e atalhos). `ask` abre a
// pergunta de "recording", "streaming" ou "multiCorder".
Item {
    id: root

    function ask(output) {
        if (output === "recording")
            stopRecording.open()
        else if (output === "streaming")
            stopStreaming.open()
        else if (output === "multiCorder")
            stopMultiCorder.open()
    }

    ConfirmDialog {
        id: stopRecording
        title: qsTr("Parar a gravação?")
        message: qsTr("A gravação está em %1. Parar agora fecha o arquivo; uma nova gravação começa outro arquivo.")
                 .arg(App.output.recordingTime)
        cancelText: qsTr("Continuar gravando")
        confirmText: qsTr("Parar a gravação")
        onConfirmed: if (App.output.recording) App.output.toggleRecording()
    }

    ConfirmDialog {
        id: stopStreaming
        title: qsTr("Encerrar a transmissão?")
        message: qsTr("Vocês estão ao vivo há %1. Encerrar desliga a transmissão em todos os destinos.")
                 .arg(App.output.streamingTime)
        cancelText: qsTr("Continuar ao vivo")
        confirmText: qsTr("Encerrar transmissão")
        onConfirmed: if (App.output.streaming) App.output.toggleStreaming()
    }

    ConfirmDialog {
        id: stopMultiCorder
        title: qsTr("Parar o MultiCorder?")
        // Só fala da gravação do program quando ela está de fato em andamento.
        message: App.output.recording
                 ? qsTr("O MultiCorder está gravando há %1. Parar agora fecha os arquivos de cada input; a gravação do program continua.")
                   .arg(App.multiCorder.time)
                 : qsTr("O MultiCorder está gravando há %1. Parar agora fecha os arquivos de cada input.")
                   .arg(App.multiCorder.time)
        cancelText: qsTr("Continuar gravando")
        confirmText: qsTr("Parar o MultiCorder")
        onConfirmed: App.multiCorder.stop()
    }
}
