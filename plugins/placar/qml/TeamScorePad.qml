pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import FourclipUi

// Os pontos de um time com os botões (aba e janela Placar): faixa da cor do time, lado, sigla,
// nome (opcional), o número grande, sets (vôlei) ou pênaltis e −1 / +1 (+2 e +3 no basquete).
// `team`: controller.home ou controller.away ({name, short, color, points, sets, shootout,
// inPlay, canRemove}); inPlay é o número que os botões mexem agora (os pênaltis, no período
// deles). O que vale agora (−1, +pontos) vem do controlador. A cor do time é dado do jogo, não do
// tema.
Rectangle {
    id: root

    required property var controller
    property string side: "home"
    property string sideLabel: ""
    property var team: ({})
    property bool showName: false
    property int numberSize: 32
    property int buttonHeight: 36

    implicitHeight: column.implicitHeight
    radius: Theme.radiusCard
    color: Theme.card
    border.color: Theme.cardBorder
    clip: true

    function pointsLabel(delta) {
        return delta === 1 ? qsTr("%1 mais 1 ponto").arg(root.sideLabel)
                           : qsTr("%1 mais %2 pontos").arg(root.sideLabel).arg(delta)
    }

    ColumnLayout {
        id: column
        anchors.fill: parent
        spacing: 6

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 8
            color: root.team.color || Theme.fieldBorder
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: 12
            Layout.topMargin: 4
            spacing: 4

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: root.sideLabel.toUpperCase()
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 11
                font.weight: Font.Bold
                font.letterSpacing: 1.2
            }
            Text {
                Layout.alignment: Qt.AlignHCenter
                text: root.team.short || ""
                color: Theme.text
                font.family: Theme.mono
                font.pixelSize: root.showName ? 22 : 14
                font.weight: Font.DemiBold
            }
            Text {
                Layout.fillWidth: true
                visible: root.showName
                text: root.team.name || ""
                horizontalAlignment: Text.AlignHCenter
                color: Theme.textButton
                font.family: Theme.sans
                font.pixelSize: 12
                elide: Text.ElideRight
            }
            Text {
                Layout.alignment: Qt.AlignHCenter
                Layout.fillHeight: root.showName
                verticalAlignment: Text.AlignVCenter
                text: String(root.team.points || 0)
                color: Theme.text
                font.family: Theme.mono
                font.pixelSize: root.numberSize
                font.weight: Font.DemiBold
                Accessible.role: Accessible.StaticText
                Accessible.name: qsTr("Pontos de %1: %2").arg(root.sideLabel).arg(root.team.points || 0)
            }
            Text {
                Layout.alignment: Qt.AlignHCenter
                visible: root.controller.usesSets || root.controller.showsShootout
                text: root.controller.usesSets ? qsTr("Sets: %1").arg(root.team.sets || 0)
                                               : qsTr("Pênaltis: %1").arg(root.team.shootout || 0)
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
                font.weight: Font.DemiBold
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 4
                spacing: 6

                TButton {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    implicitHeight: root.buttonHeight
                    enabled: root.team.canRemove === true
                    text: "−1"
                    textSize: root.buttonHeight >= 56 ? 22 : 13
                    Accessible.name: qsTr("%1 menos 1 ponto").arg(root.sideLabel)
                    onClicked: root.controller.addPoints(root.side, -1)
                }
                Repeater {
                    model: root.controller.pointButtons

                    TButton {
                        required property int modelData
                        Layout.fillWidth: true
                        Layout.preferredWidth: modelData === 1 ? 2 : 1
                        implicitHeight: root.buttonHeight
                        enabled: root.controller.canChangePoints
                        text: "+" + modelData
                        textSize: root.buttonHeight >= 56 ? 24 : 13
                        fill: Theme.primary
                        stroke: Theme.primary
                        ink: Theme.textOnPrimary
                        Accessible.name: root.pointsLabel(modelData)
                        onClicked: root.controller.addPoints(root.side, modelData)
                    }
                }
            }
        }
    }
}
