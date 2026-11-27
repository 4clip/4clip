pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// "DE ONDE VEM O SOM" do popover do canal: os aparelhos com o medidor da escuta (no máximo 5 à
// vista, o resto rola), "Ouvir de novo", a linha de estado do escolhido, a permissão do
// microfone e o cartão sem aparelhos. Trocar o aparelho de um canal no ar passa pela
// confirmação (`pendingDevice`).
ColumnLayout {
    id: picker

    property string selectedDevice
    property int exceptRow: -1
    property string pendingDevice: ""
    signal picked(string deviceId, int inputs)
    signal swapConfirmed
    signal swapCancelled

    readonly property var devices: App.audioInputs.devices
    readonly property int permission: App.audioInputs.permission
    property bool selectedHasSound: false
    property bool selectedSilent: false

    spacing: 6

    RowLayout {
        Layout.fillWidth: true
        SectionLabel { Layout.fillWidth: true; text: qsTr("DE ONDE VEM O SOM") }
        TButton {
            implicitHeight: 28
            leftPadding: 8
            rightPadding: 8
            textSize: 11
            text: qsTr("Ouvir de novo")
            onClicked: App.audioInputs.listenAgain()
        }
    }

    AudioPermissionNotice {
        Layout.fillWidth: true
        permission: picker.permission
    }

    ListView {
        id: list
        Layout.fillWidth: true
        Layout.preferredHeight: Math.min(count, 5) * 48 - (count > 0 ? 4 : 0)
        visible: App.audioInputs.deviceCount > 0
        spacing: 4
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        model: picker.devices
        Accessible.role: Accessible.List
        Accessible.name: qsTr("De onde vem o som")
        ScrollBar.vertical: ScrollBar { policy: list.contentHeight > list.height ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff }

        delegate: AudioInputRow {
            id: deviceRow
            width: list.width
            chosen: deviceId === picker.selectedDevice
            usedBy: kind === AudioInputListModel.KindDevice ? App.audioChannelChecks.usedBy(deviceId, picker.exceptRow) : ""
            onClicked: picker.picked(deviceId, inputs)
            // A linha de estado segue o aparelho escolhido.
            Binding { target: picker; property: "selectedHasSound"; value: deviceRow.hasSound; when: deviceRow.chosen }
            Binding { target: picker; property: "selectedSilent"; value: deviceRow.silent; when: deviceRow.chosen }
        }
    }

    Rectangle {
        Layout.fillWidth: true
        visible: App.audioInputs.deviceCount === 0
        implicitHeight: emptyText.implicitHeight + 24
        radius: 7
        color: Theme.card
        border.color: Theme.cardBorder
        Text {
            id: emptyText
            anchors.fill: parent
            anchors.margins: 12
            text: qsTr("Nenhuma entrada de som encontrada. Ligue a interface ou o cabo da mesa e clique em Ouvir de novo.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11.5
            wrapMode: Text.WordWrap
        }
    }

    AudioInputStatus {
        Layout.fillWidth: true
        visible: picker.selectedDevice.length > 0 && App.audioInputs.deviceCount > 0
        receiving: picker.selectedHasSound
        silent: picker.selectedSilent
    }

    WarningNote {
        Layout.fillWidth: true
        visible: picker.pendingDevice.length > 0
        text: qsTr("Este canal está no ar. Trocar o aparelho corta o som dele por um instante.")
    }
    RowLayout {
        Layout.alignment: Qt.AlignRight
        visible: picker.pendingDevice.length > 0
        spacing: 6
        TButton {
            implicitHeight: 36
            textSize: 12
            text: qsTr("Manter")
            onClicked: picker.swapCancelled()
        }
        TButton {
            implicitHeight: 36
            textSize: 12
            text: qsTr("Trocar agora")
            fill: Theme.primary
            stroke: Theme.primary
            ink: Theme.textOnPrimary
            onClicked: picker.swapConfirmed()
        }
    }

    component SectionLabel: Text {
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 11
        font.weight: Font.Bold
        font.letterSpacing: 1.2
    }
}
