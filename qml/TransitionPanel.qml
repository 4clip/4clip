import QtQuick
import QtQuick.Layouts

// Coluna central entre preview e program: Quick Play, CUT, transições e T-bar.
ColumnLayout {
    id: root

    spacing: 8

    // Altura mínima: tudo no tamanho natural, com a T-bar no mínimo dela.
    readonly property real minimumHeight: implicitHeight - tbar.implicitHeight + tbar.Layout.minimumHeight

    TButton {
        Layout.fillWidth: true
        implicitHeight: 40
        text: qsTr("Quick Play")
        fill: Theme.quickPlayFill
        stroke: Theme.quickPlayBorder
        ink: Theme.success
        enabled: !App.switcher.busy
        shortcutAction: "quickPlay"
        onClicked: App.switcher.quickPlay()
    }

    TButton {
        Layout.fillWidth: true
        implicitHeight: 40
        text: qsTr("CUT")
        font.letterSpacing: 1
        enabled: !App.switcher.busy
        shortcutAction: "cut"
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
                enabled: !App.switcher.busy
                onClicked: App.switcher.runTransition(modelData.name)
            }
        }
    }

    TBarControl {
        id: tbar
        Layout.alignment: Qt.AlignHCenter
        Layout.fillHeight: true
        Layout.minimumHeight: 70
    }

    Text {
        Layout.alignment: Qt.AlignHCenter
        text: qsTr("Última: %1").arg(App.switcher.lastTransition)
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 11
    }
}
