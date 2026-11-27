import QtQuick

// Botão principal da Playlist: Iniciar (parada), Parar (tocando) e Retomar (pausada). O mesmo
// na faixa aberta e na compacta; quem decide o que acontece é App.playlist.
TButton {
    readonly property bool resuming: App.playlist.running && App.playlist.paused

    text: !App.playlist.running ? qsTr("▶ Iniciar") : resuming ? qsTr("▶ Retomar") : qsTr("■ Parar")
    enabled: App.playlist.running || App.playlist.count > 0
    fill: App.playlist.running && !resuming ? Theme.dangerBg : Theme.primary
    stroke: App.playlist.running && !resuming ? Theme.program : Theme.primary
    ink: App.playlist.running && !resuming ? Theme.dangerText : Theme.textOnPrimary
    Accessible.name: !App.playlist.running ? qsTr("Iniciar a Playlist")
                     : resuming ? qsTr("Retomar a Playlist") : qsTr("Parar a Playlist")
    onClicked: {
        if (!App.playlist.running)
            App.playlist.start()
        else if (resuming)
            App.playlist.resume()
        else
            App.playlist.stop()
    }
}
