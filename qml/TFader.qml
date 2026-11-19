import QtQuick
import QtQuick.Controls.Basic

// Slider vertical escuro, usado nos faders de áudio e na T-bar.
Slider {
    id: control

    property int handleWidth: 22
    property int handleHeight: 12
    property color trackColor: Theme.fieldBorder

    orientation: Qt.Vertical
    padding: 2
    implicitWidth: handleWidth + 4

    background: Rectangle {
        x: control.leftPadding + (control.availableWidth - width) / 2
        y: control.topPadding
        width: 4
        height: control.availableHeight
        radius: 2
        color: control.trackColor
    }

    handle: Rectangle {
        x: control.leftPadding + (control.availableWidth - width) / 2
        y: control.topPadding + control.visualPosition * (control.availableHeight - height)
        width: control.handleWidth
        height: control.handleHeight
        radius: 3
        color: control.pressed ? Theme.faderHandlePressed : Theme.faderHandle
        border.color: control.visualFocus ? Theme.accent : Theme.faderHandleBorder
        border.width: control.visualFocus ? 2 : 1

        Rectangle {
            anchors.centerIn: parent
            width: parent.width - 8
            height: 1
            color: Theme.faderGrip
        }
    }
}
