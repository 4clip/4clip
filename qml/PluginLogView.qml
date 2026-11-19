pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Registro do processo de um plugin externo (últimas linhas de stdout/stderr), em mono.
// Só lê enquanto está aberto.
Rectangle {
    id: view

    property string pluginId
    property bool expanded: false
    property var lines: []

    visible: expanded
    implicitHeight: expanded ? 180 : 0
    radius: Theme.radiusControl
    color: Theme.frame
    border.color: Theme.cardBorder

    onExpandedChanged: reload()

    function reload() {
        if (expanded)
            lines = App.externalPlugins.log(pluginId)
    }

    Connections {
        target: App.externalPlugins
        function onLogChanged(changedId: string) {
            if (changedId === view.pluginId)
                view.reload()
        }
    }

    ScrollView {
        anchors.fill: parent
        anchors.margins: 10
        clip: true

        Text {
            width: view.width - 20
            text: view.lines.length > 0 ? view.lines.join("\n") : qsTr("Nada no registro ainda.")
            color: view.lines.length > 0 ? Theme.textSecondary : Theme.textTertiary
            font.family: Theme.mono
            font.pixelSize: 11
            wrapMode: Text.WrapAnywhere
        }
    }
}
