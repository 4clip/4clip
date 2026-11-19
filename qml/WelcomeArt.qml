import QtQuick

// Ilustração do slide das boas-vindas (coluna da esquerda). As ilustrações têm 548 px de
// largura, como no mockup, e encolhem para caber em janelas menores.
Rectangle {
    id: art

    required property int slide
    readonly property var slides: [switcherArt, flowArt, piecesArt, broadcastArt, remoteArt]

    color: Theme.frame
    clip: true
    Accessible.ignored: true

    Component { id: switcherArt; WelcomeArtSwitcher {} }
    Component { id: flowArt; WelcomeArtFlow {} }
    Component { id: piecesArt; WelcomeArtPieces {} }
    Component { id: broadcastArt; WelcomeArtBroadcast {} }
    Component { id: remoteArt; WelcomeArtRemote {} }

    Loader {
        id: loader
        anchors.centerIn: parent
        width: 548
        scale: Math.min(1, (art.width - 72) / width, (art.height - 72) / Math.max(1, height))
        sourceComponent: art.slides[Math.max(0, Math.min(art.slide, art.slides.length - 1))]
    }
}
