import QtQuick

// Sob o preview, discreto e à direita: a transição que o Quick Play vai usar ("→ Fade 0,5 s").
// O Quick Play usa sempre a primeira transição da lista (SwitcherController::quickPlay).
Item {
    id: root

    readonly property var transition: App.switcher.transitions.length > 0 ? App.switcher.transitions[0] : null

    implicitHeight: label.implicitHeight
    implicitWidth: label.implicitWidth
    visible: transition !== null

    Text {
        id: label
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        text: root.transition
              ? qsTr("→ %1 %2 s").arg(root.transition.name).arg(Number(root.transition.durationMs / 1000).toLocaleString(Qt.locale(), "f", 1))
              : ""
        color: Theme.textTertiary
        font.family: Theme.sans
        font.pixelSize: 11
        Accessible.role: Accessible.StaticText
        Accessible.name: qsTr("Próxima transição: %1").arg(root.transition ? root.transition.name : "")
    }
}
