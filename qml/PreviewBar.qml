import QtQuick
import QtQuick.Layouts

// Barra sob o preview: próxima transição e controles da mídia do input em preview.
// Composição fixa; cada parte é um componente próprio (NextTransitionLabel, MediaTransport).
ColumnLayout {
    spacing: 6

    RowLayout {
        Layout.fillWidth: true
        NextTransitionLabel { Layout.fillWidth: true }
    }

    MediaTransport {
        Layout.fillWidth: true
        inputId: App.switcher.previewId
        playable: false // ver MediaTransport: só o que está no ar toca
    }
}
