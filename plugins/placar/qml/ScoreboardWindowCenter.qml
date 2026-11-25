import QtQuick
import QtQuick.Layouts
import FourclipUi

// Centro da janela Placar: o período com ‹ › e, embaixo, o relógio grande (ClockPanel) ou, num
// período sem relógio (intervalo, sets do vôlei, pênaltis, fim de jogo), o nome do período, uma
// dica do que fazer e os sets já fechados.
ColumnLayout {
    id: root

    required property var controller
    readonly property string kind: controller.periodKind

    spacing: 14

    function hint() {
        if (root.kind === "end")
            return qsTr("Jogo encerrado. Mostre o input de tela cheia com o resultado.")
        if (root.kind === "shootout")
            return qsTr("Disputa de pênaltis: cada +1 conta um gol na disputa.")
        if (root.controller.usesSets)
            return qsTr("Sem relógio no vôlei. Use › para fechar o set: ele vai para quem tem mais pontos.")
        return qsTr("Sem relógio neste período. Use › para seguir.")
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: periodBar.implicitHeight + 16
        radius: Theme.radiusControl
        color: Theme.card
        border.color: Theme.cardBorder

        PeriodBar {
            id: periodBar
            anchors.fill: parent
            anchors.margins: 8
            controller: root.controller
            showGoTo: false
            caption: qsTr("Período")
            buttonSize: 44
            labelSize: 18
        }
    }

    Rectangle {
        Layout.fillWidth: true
        Layout.fillHeight: true
        radius: Theme.radiusWindow
        color: Theme.card
        border.color: Theme.cardBorder

        ClockPanel {
            anchors.centerIn: parent
            width: parent.width - 32
            visible: root.controller.hasClock
            controller: root.controller
            large: true
        }

        ColumnLayout {
            anchors.centerIn: parent
            width: Math.min(parent.width - 32, 360)
            visible: !root.controller.hasClock
            spacing: 6

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: root.controller.periodLabel
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 18
                font.weight: Font.DemiBold
            }
            Text {
                Layout.fillWidth: true
                text: root.hint()
                horizontalAlignment: Text.AlignHCenter
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
            Text {
                Layout.fillWidth: true
                visible: root.controller.setScores.length > 0
                text: root.controller.setScores.map(set => qsTr("%1–%2").arg(set[0]).arg(set[1])).join(" · ")
                horizontalAlignment: Text.AlignHCenter
                color: Theme.text
                font.family: Theme.mono
                font.pixelSize: 14
                wrapMode: Text.WordWrap
            }
        }
    }
}
