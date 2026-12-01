pragma ComponentBehavior: Bound

import QtQuick

// Vídeo de uma fonte de saída (program, preview ou um input), nas três camadas de sempre:
// placeholder do motor simulado, miniatura e, com `nativeVideo`, a janela nativa a 30 fps.
// Use `nativeVideo` só fora de diálogos e áreas roláveis (janelas das saídas).
Item {
    id: root

    property string sourceKind: "program" // "program" | "preview" | "input" | "none"
    property int inputId: -1
    property bool nativeVideo: false
    property bool compact: true

    readonly property bool hasVideo: ["program", "preview", "input"].indexOf(sourceKind) >= 0
    readonly property int target: sourceKind === "preview" ? VideoTarget.Preview
                                : sourceKind === "input" ? VideoTarget.Input : VideoTarget.Program
    readonly property bool surfaceActive: surfaceLoader.item ? (surfaceLoader.item as VideoSurface).active : false

    ProgramComposite {
        anchors.fill: parent
        visible: !App.thumbnails.available && root.sourceKind === "program"
        compact: root.compact
    }

    VideoView {
        anchors.fill: parent
        visible: !App.thumbnails.available && (root.sourceKind === "preview" || root.sourceKind === "input")
        inputId: root.sourceKind === "preview" ? App.switcher.previewId : root.inputId
        compact: root.compact
    }

    ThumbnailView {
        anchors.fill: parent
        visible: root.hasVideo && !root.surfaceActive
        host: App.thumbnails
        target: root.target
        inputId: root.inputId
    }

    Loader {
        id: surfaceLoader
        anchors.fill: parent
        active: root.nativeVideo && root.hasVideo
        sourceComponent: VideoSurface {
            host: App.displays
            target: root.target
            inputId: root.inputId
        }
    }
}
