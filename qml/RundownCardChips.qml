pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

// Selos no canto da miniatura do cartão da Programação: hora marcada do item (amarela quando o
// que vem antes passa dela) e quantos overlays entram com ele.
Row {
    id: chips

    property string fixedTime
    property bool late: false
    property int overlayCount: 0

    spacing: 4

    component Chip: Rectangle {
        default property alias content: inner.data
        implicitWidth: inner.implicitWidth + 8
        height: 18
        radius: 4
        color: Theme.videoBackdrop
        opacity: 0.9

        Row {
            id: inner
            x: 4
            anchors.verticalCenter: parent.verticalCenter
            spacing: 3
        }
    }

    Chip {
        visible: chips.fixedTime.length > 0

        ClockIcon {
            anchors.verticalCenter: parent.verticalCenter
            size: 10
            color: chips.late ? Theme.warning : Theme.videoLabel
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: chips.fixedTime
            color: chips.late ? Theme.warning : Theme.videoLabel
            font.family: Theme.mono
            font.pixelSize: 10
        }

        HoverHandler { id: timeHover }
        ToolTip.visible: timeHover.hovered
        ToolTip.delay: 300
        ToolTip.text: chips.late ? qsTr("Entra no ar às %1, mas o que vem antes passa dessa hora").arg(chips.fixedTime)
                                 : qsTr("Entra no ar sozinho às %1").arg(chips.fixedTime)
    }

    Chip {
        visible: chips.overlayCount > 0

        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: chips.overlayCount > 1 ? qsTr("OV×%1").arg(chips.overlayCount) : qsTr("OV")
            color: Theme.videoLabel
            font.family: Theme.mono
            font.pixelSize: 10
            font.weight: Font.DemiBold
        }

        HoverHandler { id: overlayHover }
        ToolTip.visible: overlayHover.hovered
        ToolTip.delay: 300
        ToolTip.text: qsTr("%n overlay(s) entram com este item", "", chips.overlayCount)
    }
}
