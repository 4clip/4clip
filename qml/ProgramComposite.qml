pragma ComponentBehavior: Bound

import QtQuick

// O que vai para o ar: program + transição em andamento + overlays 1–3 + FTB.
// Usado no monitor de program e na saída em tela cheia.
Item {
    id: root

    property bool compact: false

    VideoView {
        anchors.fill: parent
        inputId: App.switcher.programId
        compact: root.compact
    }

    // Input entrando durante a transição. O Wipe revela a partir do lado da direção dele; as
    // demais transições aparecem como fade nesta etapa.
    Item {
        id: incoming

        readonly property bool wipe: App.switcher.activeTransition.kind === "Wipe"
        readonly property string direction: App.switcher.activeTransition.wipeDirection
        readonly property bool horizontal: direction === "left" || direction === "right"
        readonly property real position: App.switcher.transitionPosition

        visible: App.switcher.transitioning
        x: wipe && direction === "right" ? root.width * (1 - position) : 0
        y: wipe && direction === "down" ? root.height * (1 - position) : 0
        width: wipe && horizontal ? root.width * position : root.width
        height: wipe && !horizontal ? root.height * position : root.height
        clip: true
        opacity: wipe ? 1.0 : position

        VideoView {
            x: -incoming.x
            y: -incoming.y
            width: root.width
            height: root.height
            inputId: App.switcher.incomingId
            compact: root.compact
        }
    }

    Repeater {
        model: App.overlays.channels

        delegate: Item {
            id: overlay

            required property int index
            required property var modelData
            readonly property var input: modelData >= 0 ? App.inputs.get(modelData) : null
            readonly property bool isLogo: !!input && input.kind === InputKind.Image
            // Título: o próprio quadro dele por cima (lower third só com a faixa; tela cheia cobre tudo).
            readonly property bool isTitle: !!input && input.kind === InputKind.Title

            anchors.fill: parent
            visible: input !== null

            VideoView {
                visible: overlay.isTitle
                anchors.fill: parent
                inputId: overlay.isTitle ? overlay.modelData : -1
                layered: true
                compact: root.compact
            }

            // Imagens viram um selo no canto superior direito.
            Rectangle {
                visible: overlay.isLogo
                anchors.top: parent.top
                anchors.right: parent.right
                anchors.margins: parent.height * 0.05
                width: logoText.implicitWidth + parent.height * 0.06
                height: parent.height * 0.08
                radius: 4
                color: Theme.videoOverlay
                border.color: Theme.videoOverlayBorder

                Text {
                    id: logoText
                    anchors.centerIn: parent
                    text: qsTr("LOGO")
                    color: Theme.videoText
                    font.family: Theme.sans
                    font.pixelSize: Math.round(Math.max(7, root.height * 0.035))
                    font.weight: Font.Bold
                    font.letterSpacing: 1
                }
            }

            // Demais inputs viram um lower third, empilhados por slot.
            Rectangle {
                visible: !overlay.isLogo && !overlay.isTitle
                anchors.left: parent.left
                anchors.bottom: parent.bottom
                anchors.leftMargin: parent.width * 0.05
                anchors.bottomMargin: parent.height * (0.07 + 0.17 * overlay.index)
                width: parent.width * 0.42
                height: parent.height * 0.14
                radius: 3
                color: Theme.videoOverlayStrong
                border.color: Theme.videoOverlayBorderSoft

                Rectangle {
                    id: tag
                    anchors.left: parent.left
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    width: parent.height * 0.9
                    color: Theme.videoAccent
                    Text {
                        anchors.centerIn: parent
                        text: qsTr("OV%1").arg(overlay.index + 1)
                        color: Theme.videoText
                        font.family: Theme.sans
                        font.pixelSize: Math.round(Math.max(6, root.height * 0.03))
                        font.weight: Font.Bold
                    }
                }

                Column {
                    anchors.left: tag.right
                    anchors.right: parent.right
                    anchors.leftMargin: parent.height * 0.25
                    anchors.rightMargin: parent.height * 0.2
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 1

                    Text {
                        width: parent.width
                        text: overlay.input ? (overlay.input.slideTitle || overlay.input.name) : ""
                        color: Theme.videoText
                        font.family: Theme.sans
                        font.pixelSize: Math.round(Math.max(7, root.height * 0.04))
                        font.weight: Font.Bold
                        elide: Text.ElideRight
                    }
                    Text {
                        width: parent.width
                        text: overlay.input ? (overlay.input.slideText || overlay.input.detail) : ""
                        color: Theme.videoTextSoft
                        font.family: Theme.sans
                        font.pixelSize: Math.round(Math.max(6, root.height * 0.032))
                        elide: Text.ElideRight
                        maximumLineCount: 1
                    }
                }
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.video
        opacity: App.switcher.fadeToBlack ? 1.0 : 0.0
        Behavior on opacity { NumberAnimation { duration: 500; easing.type: Easing.InOutQuad } }
    }
}
