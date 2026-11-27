import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Barra de mídia na base da miniatura (Vídeo, áudio solto, Lista): ▶/❚❚, o ícone de "som retido"
// quando toca sem sair, o tempo restante e o trilho de progresso (vermelho no ar, azul tocando
// fora do ar, cinza parado). Sempre à vista. O ▶ toca mesmo fora do ar: em "Segue o vídeo" o som
// só sai quando o input for ao ar; em "Sempre ligado" (anel vermelho) sai na hora.
Item {
    id: transport

    required property int inputId
    required property string name
    property var status: ({})
    property bool alwaysOn: false
    property bool muted: false
    property bool missingFile: false

    readonly property bool playing: status.playing === true
    readonly property int soundState: App.inputSound.revision >= 0 ? App.inputSound.stateOf(inputId) : InputSound.Silent

    function playTip() {
        if (missingFile)
            return qsTr("Arquivo não encontrado")
        if (muted)
            return qsTr("Toca mudo.")
        if (alwaysOn)
            return qsTr("Toca e o som sai agora: na transmissão e no som da igreja.")
        return qsTr("Toca aqui sem ir ao ar. O som só sai quando %1 estiver no ar.").arg(name)
    }

    visible: status.timeline === true
    implicitHeight: 22

    Rectangle {
        anchors.fill: parent
        color: Theme.videoOverlay
    }

    RowLayout {
        anchors.fill: parent
        anchors.rightMargin: 4
        spacing: 2

        TButton {
            id: play
            Layout.preferredWidth: 22
            Layout.preferredHeight: 22
            enabled: !transport.missingFile
            leftPadding: 0
            rightPadding: 0
            fill: "transparent"
            stroke: "transparent"
            Accessible.name: (transport.playing ? qsTr("Pausar %1") : qsTr("Tocar %1")).arg(transport.name)
            ToolTip.visible: hovered
            ToolTip.delay: 500
            ToolTip.text: transport.playTip()
            onClicked: App.media.playPause(transport.inputId)

            // Botão direito: voltar ao começo.
            TapHandler {
                acceptedButtons: Qt.RightButton
                onTapped: App.media.restart(transport.inputId)
            }
            contentItem: Item {
                Rectangle {
                    anchors.centerIn: parent
                    width: 16
                    height: 16
                    radius: 8
                    color: "transparent"
                    visible: transport.alwaysOn
                    border.width: 1.5
                    border.color: Theme.program
                }
                LineIcon {
                    anchors.centerIn: parent
                    size: 10
                    strokeWidth: 2.2
                    color: Theme.videoLabel
                    path: transport.playing ? "M8 5v14M16 5v14" : "M8 5v14l11-7z"
                }
            }
        }

        Item { Layout.fillWidth: true }

        // Som retido: tocando, mas o som só entra quando o input for ao ar.
        LineIcon {
            visible: transport.soundState === InputSound.Held && transport.playing
            size: 10
            color: Theme.videoTextSecondary
            path: "M4 9v6h4l5 4V5L8 9z"
            HoverHandler { id: heldHover }
            ToolTip.visible: heldHover.hovered
            ToolTip.text: qsTr("O som entra quando %1 for ao ar.").arg(transport.name)
        }

        Text {
            text: transport.status.remainingText ?? ""
            color: transport.playing ? Theme.videoLabel : Theme.videoTextSecondary
            font.family: Theme.mono
            font.pixelSize: 10
            font.weight: Font.DemiBold
            HoverHandler { id: timeHover }
            ToolTip.visible: timeHover.hovered && (transport.status.elapsedText ?? "").length > 0
            ToolTip.text: qsTr("%1 de %2").arg(transport.status.elapsedText ?? "").arg(transport.status.durationText ?? "")
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 3
        color: Theme.videoShade
        Rectangle {
            width: parent.width * Math.max(0, Math.min(1, transport.status.progress ?? 0))
            height: parent.height
            color: transport.soundState === InputSound.OnAir ? Theme.program
                 : transport.playing ? Theme.accent : Theme.textTertiary
        }
    }
}
