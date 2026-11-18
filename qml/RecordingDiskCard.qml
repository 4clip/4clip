pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Espaço em disco da pasta das gravações: GB por hora (program, MultiCorder, total), quanto cabe
// e as últimas gravações (inclusive ISOs e replays salvos, que ficam na mesma pasta).
Rectangle {
    id: card

    readonly property var disk: App.recording.disk
    readonly property bool available: disk.available === true
    readonly property real hours: disk.hours || 0

    implicitHeight: content.implicitHeight + 28
    radius: Theme.radiusCard
    color: Theme.card
    border.color: Theme.cardBorder

    component RateLabel: Text {
        property bool strong: false
        color: strong ? Theme.text : Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        font.weight: strong ? Font.DemiBold : Font.Normal
        Layout.fillWidth: true
    }
    component RateValue: Text {
        property real value: 0
        property bool strong: false
        text: qsTr("%1 GB/h").arg(card.number(value, 1))
        color: Theme.text
        font.family: Theme.mono
        font.pixelSize: 12
        font.weight: strong ? Font.DemiBold : Font.Normal
    }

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
        GridLayout {
            Layout.fillWidth: true
            Layout.topMargin: 4
            columns: 2
            columnSpacing: 10
            rowSpacing: 6

            RateLabel { text: qsTr("Program") }
            RateValue { value: App.recording.gigabytesPerHour }
            RateLabel { text: qsTr("MultiCorder") }
            RateValue { value: App.recording.isoGigabytesPerHour }
            RateLabel { text: qsTr("Total"); strong: true }
            RateValue { value: App.recording.totalGigabytesPerHour; strong: true }
        }

        RecordingDiskEstimate {
            Layout.fillWidth: true
            visible: card.available
            hours: card.hours
            level: card.disk.level || "plenty"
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
