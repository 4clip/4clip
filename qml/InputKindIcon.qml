import QtQuick

// Ícone do tipo de input (os mesmos desenhos do "Adicionar input" do mockup), para dizer de
// relance o que um item é: câmera, vídeo, slides... Input de plugin: um plugue genérico.
LineIcon {
    id: icon

    property int kind: -1

    readonly property var paths: ({
        [InputKind.Camera]: "M15 10l4.55-2.28A1 1 0 0 1 21 8.62v6.76a1 1 0 0 1-1.45.9L15 14M5 6h8a2 2 0 0 1 2 2v8a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2V8a2 2 0 0 1 2-2z",
        [InputKind.Screen]: "M5 4h14a2 2 0 0 1 2 2v8a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2V6a2 2 0 0 1 2-2zM8 20h8M12 16v4",
        [InputKind.Network]: "M12 10a2 2 0 1 0 0 4a2 2 0 1 0 0-4zM16.24 7.76a6 6 0 0 1 0 8.49M7.76 16.24a6 6 0 0 1 0-8.49M19.07 4.93a10 10 0 0 1 0 14.14M4.93 19.07a10 10 0 0 1 0-14.14",
        [InputKind.Stream]: "M12 10a2 2 0 1 0 0 4a2 2 0 1 0 0-4zM16.24 7.76a6 6 0 0 1 0 8.49M7.76 16.24a6 6 0 0 1 0-8.49M19.07 4.93a10 10 0 0 1 0 14.14M4.93 19.07a10 10 0 0 1 0-14.14",
        [InputKind.Video]: "M5 5h14a2 2 0 0 1 2 2v10a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2V7a2 2 0 0 1 2-2zM10 9l5 3-5 3z",
        [InputKind.Image]: "M5 4h14a2 2 0 0 1 2 2v12a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2V6a2 2 0 0 1 2-2zM9 8a2 2 0 1 0 0 4a2 2 0 1 0 0-4zM21 16l-5-5-9 9",
        [InputKind.List]: "M8 6h13M8 12h13M8 18h13M3 6h.01M3 12h.01M3 18h.01",
        [InputKind.Slides]: "M3 4h18M5 4v10a1 1 0 0 0 1 1h12a1 1 0 0 0 1-1V4M12 15v5M9 20h6",
        [InputKind.Title]: "M4 7V5h16v2M12 5v14M9 19h6",
        [InputKind.Browser]: "M12 3a9 9 0 1 0 0 18a9 9 0 1 0 0-18zM3 12h18M12 3a14 14 0 0 1 0 18M12 3a14 14 0 0 0 0 18",
        [InputKind.Plugin]: "M9 3v5M15 3v5M6 8h12v3a6 6 0 0 1-12 0zM12 17v4"
    })

    visible: path.length > 0
    path: paths[kind] ?? ""
    color: Theme.textSecondary
    strokeWidth: 1.8
    Accessible.ignored: true
}
