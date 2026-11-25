pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import FourclipUi

// O relógio do jogo (aba e janela Placar): tempo grande, "+3" dos acréscimos, Iniciar/Pausar,
// −1 min, −1 s, +1 s, +1 min, "Ajustar para" (m:ss; Enter aplica) e os acréscimos − +3 + (só
// com relógio progressivo). Na janela (`large`) o botão fica embaixo do tempo, maior, com a linha
// "Relógio correndo / parado" e o botão "Aplicar"; na aba, ao lado do tempo, como no mockup.
ColumnLayout {
    id: root

    required property var controller
    property bool large: false
    readonly property bool running: controller.clockRunning
    property bool invalidEntry: false

    spacing: 10

    function applyEntry() {
        root.invalidEntry = !root.controller.setClockText(entry.text)
        if (!root.invalidEntry)
            entry.text = ""
    }

    component ToggleButton: TButton {
        text: root.running ? qsTr("Pausar") : qsTr("Iniciar")
        fill: root.running ? Theme.button : Theme.primary
        stroke: root.running ? Theme.fieldBorder : Theme.primary
        ink: root.running ? Theme.text : Theme.textOnPrimary
        Accessible.checkable: true
        Accessible.checked: root.running
        onClicked: root.controller.toggleClock()
    }

    RowLayout {
        Layout.fillWidth: !root.large
        Layout.alignment: root.large ? Qt.AlignHCenter : Qt.AlignLeft
        spacing: 12

        Text {
            text: root.controller.clockText
            color: root.running ? Theme.text : Theme.textSecondary
            font.family: Theme.mono
            font.pixelSize: root.large ? 72 : 34
            font.weight: Font.DemiBold
            Accessible.role: Accessible.StaticText
            Accessible.name: qsTr("Relógio: %1").arg(root.controller.clockText)
        }
        Rectangle {
            visible: root.controller.allowsAddedTime && root.controller.added > 0
            implicitWidth: addedBadge.implicitWidth + 14
            implicitHeight: root.large ? 28 : 24
            radius: 6
            color: Theme.warningBg
            Text {
                id: addedBadge
                anchors.centerIn: parent
                text: qsTr("+%1").arg(root.controller.added)
                color: Theme.warningText
                font.family: Theme.mono
                font.pixelSize: root.large ? 16 : 13
                font.weight: Font.DemiBold
            }
        }
        Item {
            visible: !root.large
            Layout.fillWidth: true
        }
        ToggleButton {
            visible: !root.large
            implicitWidth: 120
            implicitHeight: 40
        }
    }

    Text {
        Layout.alignment: Qt.AlignHCenter
        visible: root.large
        text: root.running ? qsTr("Relógio correndo") : qsTr("Relógio parado")
        color: root.running ? Theme.success : Theme.warningText
        font.family: Theme.sans
        font.pixelSize: 12
    }
    ToggleButton {
        Layout.alignment: Qt.AlignHCenter
        visible: root.large
        implicitWidth: 260
        implicitHeight: 56
        textSize: 16
    }

    GridLayout {
        Layout.fillWidth: !root.large
        Layout.alignment: Qt.AlignHCenter
        columns: 4
        columnSpacing: 6
        Accessible.role: Accessible.Grouping
        Accessible.name: qsTr("Ajustar o relógio")

        Repeater {
            model: [
                { label: qsTr("−1 min"), delta: -60000 },
                { label: qsTr("−1 s"), delta: -1000 },
                { label: qsTr("+1 s"), delta: 1000 },
                { label: qsTr("+1 min"), delta: 60000 }
            ]

            TButton {
                required property var modelData
                Layout.fillWidth: !root.large
                implicitHeight: 36
                text: modelData.label
                textSize: 12
                onClicked: root.controller.adjustClock(modelData.delta)
            }
        }
    }

    RowLayout {
        Layout.alignment: root.large ? Qt.AlignHCenter : Qt.AlignLeft
        spacing: 16

        FormField {
            label: qsTr("Ajustar para")
            status: root.invalidEntry ? qsTr("Use minutos e segundos, como 32:10.") : ""
            statusIsWarning: true

            RowLayout {
                spacing: 6

                TTextField {
                    id: entry
                    Layout.preferredWidth: 96
                    mono: true
                    placeholderText: root.controller.clockText
                    Accessible.name: qsTr("Tempo do relógio, minutos e segundos")
                    onAccepted: root.applyEntry()
                    onTextEdited: root.invalidEntry = false
                }
                TButton {
                    visible: root.large
                    implicitHeight: 36
                    text: qsTr("Aplicar")
                    enabled: entry.text.trim().length > 0
                    onClicked: root.applyEntry()
                }
            }
        }

        FormField {
            visible: root.controller.allowsAddedTime
            label: qsTr("Acréscimos")

            RowLayout {
                spacing: 6

                TButton {
                    implicitWidth: 36
                    implicitHeight: 36
                    enabled: root.controller.added > 0
                    text: "−"
                    Accessible.name: qsTr("Acréscimos menos 1 minuto")
                    onClicked: root.controller.addAdded(-1)
                }
                Text {
                    Layout.minimumWidth: 36
                    horizontalAlignment: Text.AlignHCenter
                    text: root.controller.added > 0 ? qsTr("+%1").arg(root.controller.added) : "0"
                    color: Theme.text
                    font.family: Theme.mono
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                }
                TButton {
                    implicitWidth: 36
                    implicitHeight: 36
                    text: "+"
                    Accessible.name: qsTr("Acréscimos mais 1 minuto")
                    onClicked: root.controller.addAdded(1)
                }
            }
        }
    }
}
