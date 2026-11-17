pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic

// Lista de escolha do Take. Modelo: lista de objetos {id, name} (textRole/valueRole).
ComboBox {
    id: control

    implicitHeight: 36
    textRole: "name"
    valueRole: "id"
    font.family: Theme.sans
    font.pixelSize: 13

    contentItem: Text {
        leftPadding: 10
        rightPadding: control.indicator.width + 6
        text: control.displayText
        color: control.enabled ? Theme.text : Theme.textTertiary
        font: control.font
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    indicator: Text {
        x: control.width - width - 10
        anchors.verticalCenter: parent.verticalCenter
        text: "▾"
        color: Theme.textSecondary
        font.pixelSize: 12
    }

    background: Rectangle {
        radius: 7
        color: Theme.field
        border.color: control.visualFocus || control.popup.visible ? Theme.accentText : Theme.fieldBorder
        border.width: control.visualFocus ? 2 : 1
    }

    delegate: ItemDelegate {
        id: option

        required property var modelData
        required property int index

        width: control.width
        height: 34
        highlighted: control.highlightedIndex === index
        contentItem: Text {
            text: option.modelData[control.textRole]
            color: Theme.text
            font: control.font
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            color: option.highlighted ? Theme.selected : "transparent"
        }
    }

    popup: Popup {
        y: control.height + 4
        width: control.width
        implicitHeight: Math.min(contentItem.implicitHeight + 8, 280)
        padding: 4
        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: control.popup.visible ? control.delegateModel : null
            currentIndex: control.highlightedIndex
        }
        background: Rectangle {
            radius: 8
            color: Theme.card
            border.color: Theme.fieldBorder
        }
    }
}
