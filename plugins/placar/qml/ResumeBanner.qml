import QtQuick
import QtQuick.Layouts
import FourclipUi

// Aviso de retomada (controller.resumeNotice), na aba e na janela Placar: o placar mais novo
// salvo neste computador ou o relógio que corria quando o jogo foi salvo. Os textos vêm do C++;
// a tela só mostra e devolve a escolha ("primary" / "secondary"). Some ao escolher ou ao mexer
// no jogo.
Rectangle {
    id: root

    required property var controller
    readonly property var notice: controller.resumeNotice
    readonly property bool shown: (notice.kind || "").length > 0

    visible: shown
    implicitHeight: shown ? column.implicitHeight + 24 : 0
    radius: Theme.radiusCard
    color: Theme.warningBg
    border.color: Theme.warningBorder
    Accessible.role: Accessible.AlertMessage
    Accessible.name: notice.text || ""

    ColumnLayout {
        id: column
        anchors.fill: parent
        anchors.margins: 12
        spacing: 10

        Text {
            Layout.fillWidth: true
            text: root.notice.text || ""
            color: Theme.warningText
            font.family: Theme.sans
            font.pixelSize: 13
            wrapMode: Text.WordWrap
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            TButton {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                implicitHeight: 36
                text: root.notice.primary || ""
                fill: Theme.primary
                stroke: Theme.primary
                ink: Theme.textOnPrimary
                onClicked: root.controller.resolveResume("primary")
            }
            TButton {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                implicitHeight: 36
                text: root.notice.secondary || ""
                onClicked: root.controller.resolveResume("secondary")
            }
        }
    }
}
