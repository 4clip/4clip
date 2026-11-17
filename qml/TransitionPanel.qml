import QtQuick
import QtQuick.Layouts

// Coluna central entre preview e program: Quick Play, CUT, transições e T-bar.
ColumnLayout {
    id: root

    spacing: 8

    TButton {
        Layout.fillWidth: true
        implicitHeight: 40
        text: qsTr("Quick Play")
        fill: "#14301F"
        stroke: "#1F5A35"
        ink: Theme.success
        enabled: !App.switcher.transitioning
        onClicked: App.switcher.quickPlay()
    }

    TButton {
        Layout.fillWidth: true
        implicitHeight: 40
        text: qsTr("CUT")
        font.letterSpacing: 1
        enabled: !App.switcher.transitioning
        onClicked: App.switcher.cut()
    }

    GridLayout {
        Layout.fillWidth: true
        columns: 2
        rowSpacing: 6
        columnSpacing: 6

        Repeater {
            model: App.switcher.transitions

            delegate: TButton {
                required property var modelData
                readonly property bool current: App.switcher.lastTransition === modelData.name

                Layout.fillWidth: true
                implicitHeight: 40
                leftPadding: 4
                rightPadding: 4
                textSize: 12
                text: modelData.name
                subtitle: qsTr("%1 s").arg(Number(modelData.durationMs / 1000).toLocaleString(Qt.locale(), "f", 1))
                fill: current ? Theme.selected : Theme.button
                stroke: current ? Theme.accent : Theme.fieldBorder
                enabled: !App.switcher.transitioning
                onClicked: App.switcher.runTransition(modelData.name)
            }
        }
    }

    // T-bar: arraste para baixo para levar o preview ao ar.
    TFader {
        id: tbar
        Layout.alignment: Qt.AlignHCenter
        Layout.fillHeight: true
        Layout.minimumHeight: 70
        from: 1.0
        to: 0.0
        value: 0.0
        handleWidth: 30
        handleHeight: 14
        trackColor: Theme.panelBorder
        Accessible.name: qsTr("T-bar de transição")
        onMoved: App.switcher.setTBar(value)

        Connections {
            target: App.switcher
            function onTransitioningChanged() {
                if (!App.switcher.transitioning)
                    tbar.value = 0.0
            }
        }
    }

    Text {
        Layout.alignment: Qt.AlignHCenter
        text: qsTr("Última: %1").arg(App.switcher.lastTransition)
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 11
    }
}
