import QtQuick
import QtQuick.Layouts

// Um input na lista do MultiCorder: número, nome, tipo, GB/h e o interruptor "gravar em separado".
// Input só de áudio grava WAV: a linha mostra o formato (taxa do motor e profundidade) no lugar
// do tipo e a miniatura esverdeada do mockup.
Rectangle {
    id: row

    property var input: ({})
    property real gigabytesPerHour: 0

    readonly property bool marked: input.marked === true
    readonly property bool audioOnly: input.audioOnly === true
    readonly property real kilohertz: App.sampleRate.running / 1000
    readonly property string wavDetail: qsTr("Só áudio · WAV %1 kHz %2 bits")
        .arg(Number(kilohertz).toLocaleString(Qt.locale(), "f", Number.isInteger(kilohertz) ? 0 : 1))
        .arg(App.recording.wavBitsPerSample)

    implicitHeight: 52
    color: marked ? Theme.card : Theme.panel

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 1
        color: Theme.cardBorder
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        spacing: 12

        Rectangle {
            Layout.preferredWidth: 54
            Layout.preferredHeight: 30
            radius: 4
            color: row.audioOnly ? Theme.audioThumb : Theme.frame
            border.color: Theme.cardBorder
            Text {
                anchors.centerIn: parent
                text: row.input.number || ""
                color: Theme.textButton
                font.family: Theme.sans
                font.pixelSize: 10
                font.weight: Font.Bold
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 1
            Text {
                Layout.fillWidth: true
                text: row.input.name || ""
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 13
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }
            Text {
                Layout.fillWidth: true
                text: row.audioOnly ? row.wavDetail : (row.input.detail || "")
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
                elide: Text.ElideRight
            }
        }

        Text {
            Layout.preferredWidth: 110
            horizontalAlignment: Text.AlignRight
            text: qsTr("%1 GB/h").arg(Number(row.gigabytesPerHour).toLocaleString(Qt.locale(), "f", 1))
            color: row.marked ? Theme.text : Theme.textTertiary
            font.family: Theme.mono
            font.pixelSize: 12
        }

        TSwitch {
            Layout.preferredWidth: 40
            checked: row.marked
            Accessible.name: qsTr("Gravar %1 em arquivo separado").arg(row.input.name || "")
            onToggled: {
                App.multiCorder.setMarked(row.input.id, checked)
                checked = Qt.binding(() => row.marked)
            }
        }
    }
}
