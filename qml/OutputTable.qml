pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Tabela das quatro saídas externas: cabeçalho e uma OutputRow por saída.
Rectangle {
    id: table

    property var sourceChoices: []
    property var destinationChoices: []

    implicitHeight: rows.implicitHeight + 2
    radius: Theme.radiusControl
    color: "transparent"
    border.color: Theme.cardBorder
    clip: true

    ColumnLayout {
        id: rows
        anchors.fill: parent
        anchors.margins: 1
        spacing: 0

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 34
            color: Theme.panel

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                spacing: 12
                Header { Layout.preferredWidth: 96; text: qsTr("SAÍDA") }
                Header { Layout.fillWidth: true; Layout.preferredWidth: 100; text: qsTr("FONTE (O QUE MOSTRAR)") }
                Header { Layout.fillWidth: true; Layout.preferredWidth: 130; text: qsTr("DESTINO (ONDE)") }
                Header { Layout.fillWidth: true; Layout.preferredWidth: 100; text: qsTr("SITUAÇÃO") }
                Header { Layout.preferredWidth: 64; text: qsTr("ATIVA") }
            }
        }

        Repeater {
            model: App.externalOutputs.outputs
            OutputRow {
                Layout.fillWidth: true
                sourceChoices: table.sourceChoices
                destinationChoices: table.destinationChoices
            }
        }
    }

    component Header: Text {
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 11
        font.weight: Font.Bold
        font.letterSpacing: 0.6
        elide: Text.ElideRight
    }
}
