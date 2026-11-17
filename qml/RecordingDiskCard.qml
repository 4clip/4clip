pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Espaço em disco da pasta das gravações: quanto cabe e as últimas gravações.
Rectangle {
    id: card

    readonly property var disk: App.recording.disk
    readonly property bool available: disk.available === true
    readonly property real hours: disk.hours || 0
    readonly property color verdict: hours < 4 ? Theme.dangerText : hours < 12 ? Theme.warning : Theme.success

    implicitHeight: content.implicitHeight + 28
    radius: Theme.radiusCard
    color: Theme.card
    border.color: Theme.cardBorder

    function number(value, digits) {
        return Number(value).toLocaleString(Qt.locale(), "f", digits)
    }

    ColumnLayout {
        id: content
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        anchors.margins: 14
        spacing: 8

        Text {
            text: qsTr("Espaço em disco").toUpperCase()
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11
            font.weight: Font.Bold
            font.letterSpacing: 1.2
        }
        Text {
            Layout.fillWidth: true
            visible: !card.available
            text: qsTr("A pasta das gravações não está disponível. Se ela fica num disco externo, confira se ele está conectado, ou escolha outra pasta.")
            color: Theme.dangerText
            font.family: Theme.sans
            font.pixelSize: 13
            wrapMode: Text.WordWrap
        }
        Text {
            Layout.fillWidth: true
            visible: card.available
            text: qsTr("%1 · %2 GB livres de %3 GB").arg(card.disk.volume || "")
                  .arg(card.number(card.disk.freeGigabytes || 0, 0)).arg(card.number(card.disk.totalGigabytes || 0, 0))
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 14
            font.weight: Font.DemiBold
        }
        Text {
            Layout.fillWidth: true
            visible: card.available
            text: card.hours < 4 ? qsTr("Cabem cerca de %1 h. Pouco para um culto longo: libere espaço ou use outro disco.").arg(card.number(card.hours, 1))
                : card.hours < 12 ? qsTr("Cabem cerca de %1 h. Dá para alguns cultos: copie as gravações para um HD externo toda semana.").arg(card.number(card.hours, 1))
                                  : qsTr("Cabem cerca de %1 h. Sobra espaço para vários cultos.").arg(card.number(card.hours, 0))
            color: card.verdict
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }

        Text {
            Layout.topMargin: 6
            visible: App.recording.recent.length > 0
            text: qsTr("Gravações recentes")
            color: Theme.textButton
            font.family: Theme.sans
            font.pixelSize: 12
            font.weight: Font.DemiBold
        }
        Repeater {
            model: App.recording.recent
            Text {
                required property var modelData
                Layout.fillWidth: true
                text: modelData.name
                color: Theme.textSecondary
                font.family: Theme.mono
                font.pixelSize: 12
                elide: Text.ElideMiddle
            }
        }
        TButton {
            implicitHeight: 32
            textSize: 12
            text: qsTr("Abrir pasta")
            enabled: card.available
            onClicked: App.recording.openFolder()
        }
    }
}
