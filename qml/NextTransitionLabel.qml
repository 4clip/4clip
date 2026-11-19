import QtQuick

// Sob o preview, discreto e à direita: a transição que o Quick Play vai usar ("→ Fade 0,5 s").
// É a transição própria do input em preview, se ele tiver, ou o botão 1 (SwitcherController).
Item {
    id: root

    readonly property var transition: App.switcher.quickPlayTransition.name ? App.switcher.quickPlayTransition : null
    readonly property string timing: transition === null ? ""
                                   : transition.kind === "Cut" ? ""
                                   : transition.kind === "Stinger" ? qsTr("auto")
                                   : qsTr("%1 s").arg(Number(transition.durationMs / 1000).toLocaleString(Qt.locale(), "f", 1))

    implicitHeight: label.implicitHeight
    implicitWidth: label.implicitWidth
    visible: transition !== null

    Text {
        id: label
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        text: root.transition
              ? qsTr("→ %1 %2").arg(root.transition.name).arg(root.timing).trim()
              : ""
        color: Theme.textTertiary
        font.family: Theme.sans
        font.pixelSize: 11
        Accessible.role: Accessible.StaticText
        Accessible.name: qsTr("Próxima transição: %1").arg(root.transition ? root.transition.name : "")
    }
}
