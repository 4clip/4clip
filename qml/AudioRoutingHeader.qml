pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import FourclipUi

// Cabeçalho da tabela de roteamento: CANAL e uma coluna por mixagem (Master, A–E). Bus
// desligado aparece apagado. Mesmas larguras do AudioRoutingRow.
Rectangle {
    id: header

    required property AudioSettingsController audio
    required property var columns // ["M", "A".."E"]

    implicitHeight: 34
    color: Theme.panel
    radius: Theme.radiusControl

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        spacing: 8

        Text {
            Layout.fillWidth: true
            text: qsTr("Canal").toUpperCase()
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11
            font.weight: Font.Bold
            font.letterSpacing: 1.0
        }

        Repeater {
            model: header.columns

            Text {
                required property string modelData
                required property int index
                readonly property var bus: index > 0 ? header.audio.buses[index - 1] : null
                readonly property bool usable: !bus || bus.active

                Layout.preferredWidth: 72
                horizontalAlignment: Text.AlignHCenter
                text: bus ? (bus.name.length > 0 ? bus.name : qsTr("Bus %1").arg(modelData)) : qsTr("Master")
                color: usable ? Theme.text : Theme.textTertiary
                font.family: Theme.sans
                font.pixelSize: 11
                font.weight: Font.Bold
                elide: Text.ElideRight
            }
        }
    }
}
