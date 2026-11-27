pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Botões do rodapé do cartão: overlays 1–3, opções (o mesmo que o botão direito), mudo e Cut
// (direto para o program).
RowLayout {
    id: actions

    property int inputId: -1
    property string name
    property bool muted: false
    property bool isProgram: false

    signal optionsRequested()

    spacing: 3

    Repeater {
        model: App.overlays.channelCount

        delegate: TButton {
            required property int index
            readonly property bool active: App.overlays.channels[index] === actions.inputId

            implicitWidth: 20
            implicitHeight: 20
            leftPadding: 0
            rightPadding: 0
            textSize: 10
            text: index + 1
            fill: active ? Theme.primary : Theme.button
            stroke: active ? Theme.accent : Theme.fieldBorder
            ink: active ? Theme.textOnPrimary : Theme.textButton
            Accessible.name: (active ? qsTr("Tirar %1 do overlay %2") : qsTr("Colocar %1 no overlay %2")).arg(actions.name).arg(index + 1)
            onClicked: App.overlays.toggle(index, actions.inputId)
        }
    }

    Item { Layout.fillWidth: true }

    TButton {
        id: optionsButton
        implicitWidth: 22
        implicitHeight: 20
        leftPadding: 0
        rightPadding: 0
        ToolTip.visible: hovered
        ToolTip.delay: 600
        ToolTip.text: qsTr("Opções de %1").arg(actions.name)
        Accessible.name: qsTr("Opções de %1").arg(actions.name)
        onClicked: actions.optionsRequested()

        GearIcon {
            anchors.centerIn: parent
            size: 12
            color: optionsButton.hovered ? Theme.text : Theme.textButton
            hole: optionsButton.fill
        }
    }

    TButton {
        implicitWidth: 22
        implicitHeight: 20
        leftPadding: 0
        rightPadding: 0
        textSize: 10
        text: actions.muted ? "×" : "♪"
        fill: actions.muted ? Theme.dangerBg : Theme.button
        stroke: actions.muted ? Theme.dangerBorder : Theme.fieldBorder
        ink: actions.muted ? Theme.dangerText : Theme.textButton
        Accessible.name: (actions.muted ? qsTr("Tirar mudo de %1") : qsTr("Mutar %1")).arg(actions.name)
        onClicked: App.inputLibrary.toggleMute(actions.inputId)
    }

    TButton {
        implicitWidth: 34
        implicitHeight: 20
        leftPadding: 0
        rightPadding: 0
        textSize: 10
        text: qsTr("Cut")
        fill: Theme.dangerBg
        stroke: Theme.dangerBorder
        ink: Theme.dangerText
        enabled: !actions.isProgram && !App.switcher.transitioning
        Accessible.name: qsTr("Cortar %1 direto para o program").arg(actions.name)
        onClicked: App.switcher.cutDirect(actions.inputId)
    }
}
