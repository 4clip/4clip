pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import TakeUi

// Versículos de um capítulo ou de uma passagem (mockup AddBible): número e texto, a faixa
// escolhida realçada e o versículo atual com o selo `badge` ("NO PREVIEW" no formulário, "ATUAL"
// na aba e na janela: o plugin não sabe se o input está no program, então nunca diz "no ar").
// Registro sem texto na versão aparece apagado e não é clicável. Modelo: o VerseListModel do
// BiblePicker ou um ListModel com os mesmos papéis (number, label, text, blank, inRange, current).
ListView {
    id: root

    property string badge
    signal picked(int number)

    clip: true
    spacing: 4
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar {}

    delegate: Rectangle {
        id: verse

        required property int number
        required property string label
        required property string text
        required property bool blank
        required property bool inRange
        required property bool current

        width: root.width
        implicitHeight: Math.max(36, line.implicitHeight + 14)
        radius: Theme.radiusControl
        color: verse.inRange || verse.current ? Theme.selected : Theme.field
        border.color: verse.current ? Theme.accent : (verse.inRange ? Theme.accentText : Theme.cardBorder)
        border.width: verse.current ? 2 : 1
        opacity: verse.blank ? 0.6 : 1.0
        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Versículo %1").arg(verse.label)
        Accessible.onPressAction: verse.pick()

        function pick() {
            if (!verse.blank)
                root.picked(verse.number)
        }

        RowLayout {
            id: line
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            spacing: 10

            Text {
                Layout.preferredWidth: 40
                Layout.alignment: Qt.AlignTop
                text: verse.label
                color: verse.inRange ? Theme.accentText : Theme.textSecondary
                font.family: Theme.mono
                font.pixelSize: 12
                font.weight: Font.Bold
            }
            Text {
                Layout.fillWidth: true
                text: verse.blank ? qsTr("(sem texto nesta versão)") : verse.text
                color: verse.blank ? Theme.textTertiary : (verse.inRange ? Theme.text : Theme.textSecondary)
                font.family: Theme.sans
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }
            Rectangle {
                Layout.alignment: Qt.AlignTop
                visible: verse.current && root.badge.length > 0
                implicitWidth: tag.implicitWidth + 12
                implicitHeight: tag.implicitHeight + 6
                radius: 4
                color: Theme.accent

                Text {
                    id: tag
                    anchors.centerIn: parent
                    text: root.badge
                    color: Theme.textOnPrimary
                    font.family: Theme.sans
                    font.pixelSize: 10
                    font.weight: Font.Bold
                    font.letterSpacing: 0.8
                }
            }
        }

        MouseArea {
            anchors.fill: parent
            enabled: !verse.blank
            cursorShape: Qt.PointingHandCursor
            onClicked: verse.pick()
        }
    }
}
