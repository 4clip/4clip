import QtQuick

// Linha de estado da Playlist: parada, tocando (item e tempo) ou pausada (com o motivo).
Text {
    text: {
        if (App.playlist.count === 0)
            return qsTr("Lista vazia")
        if (!App.playlist.running)
            return qsTr("%n item(ns) · parada", "", App.playlist.count)
        if (App.playlist.pausedByCut)
            return qsTr("Pausada: você cortou para %1").arg(App.playlist.cutInputName)
        if (App.playlist.paused)
            return qsTr("Pausada por você")
        if (App.playlist.currentIndex < 0)
            return qsTr("Próximo em %1").arg(App.playlist.remainingText)
        return qsTr("Item %1 de %2 · troca em %3").arg(App.playlist.currentIndex + 1)
            .arg(App.playlist.count).arg(App.playlist.remainingText)
    }
    color: App.playlist.paused ? Theme.warningText : App.playlist.running ? Theme.accentText : Theme.textSecondary
    font.family: Theme.mono
    font.pixelSize: 11
    elide: Text.ElideRight
}
