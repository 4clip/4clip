import QtQuick
import QtQuick.Layouts

// Barra sob o program: loudness, estado da saída e controles da mídia do input no ar.
// Composição fixa; cada parte é um componente próprio.
ColumnLayout {
    spacing: 6

    RowLayout {
        Layout.fillWidth: true
        spacing: 12
        LoudnessReadout {}
        ProgramStatusLine { Layout.fillWidth: true }
    }

    MediaTransport {
        Layout.fillWidth: true
        inputId: App.switcher.programId
    }
}
