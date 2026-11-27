import QtQuick

// Arquivos arrastados do Finder (ou do Explorer) sobre a grade de inputs. Mostra quantos viram
// input e quantos ficam de fora (a conta é do App.fileDrop); ao soltar, avisa a grade com as URLs
// e o ponto, para ela criar os inputs na posição. Quem decide o tipo de cada arquivo é o C++.
DropArea {
    id: root

    // Parte visível da grade (a área cobre o conteúdo inteiro do Flickable).
    property real viewY: 0
    property real viewHeight: height

    property int acceptedCount: 0
    property int skippedCount: 0
    readonly property bool active: containsDrag

    signal moved(real x, real y)
    signal filesDropped(list<url> urls, real x, real y)

    keys: ["text/uri-list"]

    onEntered: drag => {
        const counts = App.fileDrop.preview(drag.urls)
        acceptedCount = counts.accepted
        skippedCount = counts.skipped
        drag.accept(Qt.CopyAction)
        moved(drag.x, drag.y)
    }
    onPositionChanged: drag => moved(drag.x, drag.y)
    onDropped: drop => {
        drop.accept(Qt.CopyAction)
        filesDropped(drop.urls, drop.x, drop.y)
    }

    Rectangle {
        visible: root.active
        y: root.viewY
        width: root.width
        height: root.viewHeight
        radius: Theme.radiusCard
        color: Qt.alpha(Theme.accent, 0.06)
        border.color: Theme.accent
        border.width: 2

        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 14
            width: hint.implicitWidth + 28
            height: 34
            radius: height / 2
            color: Theme.selected
            border.color: Theme.accent

            Text {
                id: hint
                anchors.centerIn: parent
                text: root.acceptedCount === 0 ? qsTr("Nenhum destes arquivos vira input")
                    : root.skippedCount === 0 ? qsTr("Soltar %n arquivo(s)", "", root.acceptedCount)
                    : qsTr("Soltar %1 · %2").arg(qsTr("%n arquivo(s)", "", root.acceptedCount))
                                           .arg(qsTr("%n fica(m) de fora", "", root.skippedCount))
                color: Theme.accentTextStrong
                font.family: Theme.sans
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }
        }
    }
}
