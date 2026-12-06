pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic

// Lista de escolha do 4clip. Modelo: lista de objetos {id, name} (textRole/valueRole).
ComboBox {
    id: control

    // Papel opcional com false nas opções que não podem ser escolhidas (aparecem apagadas).
    property string enabledRole: ""

    // Se a opção pode ser escolhida (enabledRole). Só modelos em lista (JS ou QVariantList).
    function isChoosable(i) {
        if (enabledRole.length === 0 || i < 0 || i >= count || !model)
            return true
        const entry = model[i]
        return !entry || typeof entry !== "object" || entry[enabledRole] !== false
    }

    // Próxima opção que pode ser escolhida a partir de `from`, andando `step` (+1 ou -1).
    function nextChoosable(from, step) {
        for (let i = from + step; i >= 0 && i < count; i += step) {
            if (isChoosable(i))
                return i
        }
        return -1
    }

    // Com a lista fechada, as setas pulam as opções apagadas (o padrão escolheria qualquer uma).
    // Só emitem activated(index): quem usa enabledRole liga currentIndex ao valor aplicado
    // (indexOfValue) e lê a escolha com valueAt(index), para a lista nunca mostrar o que o
    // controlador recusou.
    function stepTo(step, event) {
        if (popup.visible || enabledRole.length === 0)
            return
        event.accepted = true
        const target = nextChoosable(currentIndex, step)
        if (target >= 0)
            activated(target)
    }

    implicitHeight: 36
    Keys.onUpPressed: event => stepTo(-1, event)
    Keys.onDownPressed: event => stepTo(1, event)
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
        enabled: control.enabledRole.length === 0 || option.modelData[control.enabledRole] !== false
        highlighted: control.highlightedIndex === index
        contentItem: Text {
            text: option.modelData[control.textRole]
            color: option.enabled ? Theme.text : Theme.textTertiary
            font: control.font
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            color: option.highlighted ? Theme.selected : "transparent"
        }
    }

    popup: Popup {
        id: list

        // A lista aberta por cima de um monitor suspende só o vídeo nativo dele.
        ModalTracker { watched: list }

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
