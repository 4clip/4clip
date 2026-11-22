import QtQuick
import QtQuick.Layouts

// Um quadro do multiview (delegate de App.multiview.cells): vídeo, borda de tally, faixa
// com selo (PGM, PRV, NO AR, PRÓX) e nome, e medidores de áudio L/R colados à direita. Com
// `nativeVideo`, a faixa fica embaixo do vídeo e os medidores ao lado, porque a janela nativa
// cobriria qualquer coisa desenhada por cima.
Item {
    id: cell

    required property int index
    required property int number
    required property string sourceKind
    required property int inputId
    required property int inputNumber
    required property string name
    required property string tally
    required property bool meter
    required property bool muted
    required property real levelLeft
    required property real levelRight

    property bool nativeVideo: false
    property bool selectable: false
    property bool selected: false
    signal picked

    readonly property int textSize: Math.round(Math.max(9, Math.min(14, height * 0.075)))
    readonly property int borderWidth: tally.length > 0 ? 2 : 1
    readonly property int meterBarWidth: Math.max(3, Math.round(height * 0.02))
    readonly property string tag: sourceKind === "program" ? qsTr("PGM")
                                 : sourceKind === "preview" ? qsTr("PRV")
                                 : tally === "program" ? qsTr("NO AR")
                                 : tally === "preview" ? qsTr("PRÓX") : ""
    readonly property bool greenTag: sourceKind === "preview" || (sourceKind === "input" && tally === "preview")
    readonly property string label: sourceKind === "input" ? qsTr("%1 · %2").arg(inputNumber).arg(name)
                                  : sourceKind === "program" ? qsTr("Program")
                                  : sourceKind === "preview" ? qsTr("Preview") : qsTr("Vazio")

    activeFocusOnTab: selectable
    Accessible.role: Accessible.Button
    Accessible.name: qsTr("Quadro %1: %2").arg(number).arg(label)
    Accessible.onPressAction: picked()
    Keys.onSpacePressed: picked()
    Keys.onReturnPressed: picked()

    Rectangle {
        id: frame
        anchors.fill: parent
        radius: 3
        color: Theme.videoFrame
        border.color: cell.tally === "program" ? Theme.program : cell.tally === "preview" ? Theme.preview : Theme.videoFrameBorder
        border.width: cell.borderWidth
    }

    OutputVideo {
        anchors.fill: parent
        anchors.margins: cell.borderWidth
        anchors.bottomMargin: cell.nativeVideo && strip.visible ? strip.height + cell.borderWidth : cell.borderWidth
        anchors.rightMargin: cell.nativeVideo && meters.visible ? meters.width + cell.borderWidth : cell.borderWidth
        visible: cell.sourceKind !== "none"
        sourceKind: cell.sourceKind
        inputId: cell.inputId
        nativeVideo: cell.nativeVideo
    }

    Rectangle {
        id: strip
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: cell.borderWidth
        height: cell.textSize + 8
        visible: App.multiview.names || cell.tag.length > 0
        color: Qt.alpha(Theme.videoBackdrop, 0.8)

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 5
            anchors.rightMargin: 5
            spacing: 4

            Rectangle {
                visible: cell.tag.length > 0
                Layout.preferredWidth: tagText.implicitWidth + 8
                Layout.preferredHeight: tagText.implicitHeight + 2
                radius: 3
                color: cell.greenTag ? Theme.previewLabel : Theme.programLabel
                Text {
                    id: tagText
                    anchors.centerIn: parent
                    text: cell.tag
                    color: Theme.videoText
                    font.family: Theme.sans
                    font.pixelSize: Math.max(8, cell.textSize - 2)
                    font.weight: Font.Bold
                    font.letterSpacing: 0.6
                }
            }
            Text {
                Layout.fillWidth: true
                visible: App.multiview.names
                text: cell.label
                color: Theme.videoLabel
                font.family: Theme.sans
                font.pixelSize: cell.textSize
                elide: Text.ElideRight
            }
        }
    }

    Rectangle {
        id: meters
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: strip.visible ? strip.top : parent.bottom
        anchors.margins: cell.borderWidth
        anchors.bottomMargin: strip.visible ? 0 : cell.borderWidth
        width: meterRow.implicitWidth + 4
        visible: cell.meter
        color: Qt.alpha(Theme.videoBackdrop, 0.8)

        Row {
            id: meterRow
            anchors.fill: parent
            anchors.margins: 2
            spacing: 1

            AudioMeter {
                width: cell.meterBarWidth
                height: meterRow.height
                levelDb: cell.levelLeft
                dimmed: cell.muted
                trackColor: Theme.videoFrameBorder
            }
            AudioMeter {
                width: cell.meterBarWidth
                height: meterRow.height
                levelDb: cell.levelRight
                dimmed: cell.muted
                trackColor: Theme.videoFrameBorder
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        anchors.margins: -4
        visible: cell.selected || cell.activeFocus
        color: "transparent"
        radius: 5
        border.color: Theme.accentText
        border.width: 2
    }

    MouseArea {
        anchors.fill: parent
        enabled: cell.selectable
        cursorShape: Qt.PointingHandCursor
        onClicked: cell.picked()
    }
}
