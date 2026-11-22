import QtQuick
import QtQuick.Layouts

// Barra sob o preview: controles da mídia do input em preview (MediaTransport).
ColumnLayout {
    spacing: 6

    MediaTransport {
        Layout.fillWidth: true
        inputId: App.switcher.previewId
        playable: false // ver MediaTransport: só o que está no ar toca
    }
}
