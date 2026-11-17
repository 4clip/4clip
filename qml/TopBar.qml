import QtQuick
import QtQuick.Layouts

// Barra superior: marca, preset aberto, estatísticas do motor e status REC / AO VIVO.
Rectangle {
    id: root

    implicitHeight: 48
    radius: Theme.radiusCard
    color: Theme.panel
    border.color: Theme.panelBorder

    component Stat: Row {
        property string label
        property string value
        spacing: 6
        Text {
            text: parent.label
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11
            font.weight: Font.DemiBold
            anchors.verticalCenter: parent.verticalCenter
        }
        Text {
            text: parent.value
            color: Theme.text
            font.family: Theme.mono
            font.pixelSize: 12
            font.weight: Font.DemiBold
            anchors.verticalCenter: parent.verticalCenter
        }
    }

    component StatusPill: Rectangle {
        property string label
        property string time
        property bool active
        implicitWidth: pillRow.implicitWidth + 20
        implicitHeight: 28
        radius: 14
        color: active ? Theme.dangerBg : Theme.button
        border.color: active ? Theme.program : Theme.fieldBorder
        Row {
            id: pillRow
            anchors.centerIn: parent
            spacing: 7
            Rectangle {
                width: 8; height: 8; radius: 4
                anchors.verticalCenter: parent.verticalCenter
                color: parent.parent.active ? Theme.program : Theme.textTertiary
            }
            Text {
                text: parent.parent.label
                color: parent.parent.active ? "#FFFFFF" : Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 11
                font.weight: Font.Bold
                anchors.verticalCenter: parent.verticalCenter
            }
            Text {
                text: parent.parent.time
                color: parent.parent.active ? "#FFFFFF" : Theme.textTertiary
                font.family: Theme.mono
                font.pixelSize: 12
                font.weight: Font.DemiBold
                anchors.verticalCenter: parent.verticalCenter
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: 10
        spacing: 10

        Rectangle {
            Layout.preferredWidth: 22
            Layout.preferredHeight: 22
            radius: 6
            color: Theme.programLabel
            Text {
                anchors.centerIn: parent
                text: "T"
                color: "#FFFFFF"
                font.family: Theme.sans
                font.pixelSize: 13
                font.weight: Font.Bold
            }
        }

        Text {
            text: "Take"
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 15
            font.weight: Font.Bold
        }

        TButton {
            implicitHeight: 30
            textSize: 12
            text: App.projectName + "  ▾"
            enabled: false // abrir presets: etapa 4
        }

        TButton {
            implicitHeight: 30
            textSize: 12
            text: qsTr("Salvar preset")
            enabled: false // salvar presets: etapa 4
        }

        Text {
            text: qsTr("%1 · motor %2").arg(App.formatLabel).arg(App.engineName.toLowerCase())
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
        }

        Item { Layout.fillWidth: true }

        Stat { label: "FPS"; value: App.stats.fps.toFixed(2) }
        Stat { label: "Render"; value: App.stats.renderMs.toFixed(1) + " ms" }
        Stat { label: "CPU"; value: Math.round(App.stats.cpu) + "%" }
        Stat { label: "GPU"; value: App.stats.gpu < 0 ? "—" : Math.round(App.stats.gpu) + "%" }

        StatusPill { label: "REC"; time: App.output.recordingTime; active: App.output.recording }
        StatusPill { label: "AO VIVO"; time: App.output.streamingTime; active: App.output.streaming }
    }
}
