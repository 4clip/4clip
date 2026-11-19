import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Slider horizontal com rótulo (e dica no "i") à esquerda e valor à direita, como nas abas
// do painel de propriedades. Itens filhos entram no fim do cabeçalho (ex.: "Restaurar").
// `value` segue quem o define mesmo depois de arrastar; quem usa grava no `moved`.
ColumnLayout {
    id: row

    property string label
    property string info: ""
    property string display
    property real value
    property alias from: slider.from
    property alias to: slider.to
    property alias stepSize: slider.stepSize
    default property alias extra: header.data
    signal moved(real value)

    Layout.fillWidth: true
    spacing: 6

    RowLayout {
        id: header
        Layout.fillWidth: true
        spacing: 6

        Text {
            text: row.label
            color: Theme.textButton
            font.family: Theme.sans
            font.pixelSize: 12
        }
        InfoTip {
            visible: row.info.length > 0
            text: row.info
        }
        Item { Layout.fillWidth: true }
        Text {
            text: row.display
            color: Theme.text
            font.family: Theme.mono
            font.pixelSize: 12
        }
    }

    Slider {
        id: slider
        Layout.fillWidth: true
        implicitHeight: 20
        padding: 0
        snapMode: Slider.SnapAlways
        Accessible.name: row.label
        onMoved: row.moved(value)

        // Binding (e não `value:`) para continuar seguindo o rascunho depois de arrastar.
        Binding on value { value: row.value }

        background: Rectangle {
            x: slider.leftPadding
            y: slider.topPadding + (slider.availableHeight - height) / 2
            width: slider.availableWidth
            height: 4
            radius: 2
            color: Theme.fieldBorder

            Rectangle {
                width: slider.visualPosition * parent.width
                height: parent.height
                radius: 2
                color: Theme.accent
            }
        }

        handle: Rectangle {
            x: slider.leftPadding + slider.visualPosition * (slider.availableWidth - width)
            y: slider.topPadding + (slider.availableHeight - height) / 2
            width: 16
            height: 16
            radius: 8
            color: slider.pressed ? Theme.accentTextStrong : Theme.sliderHandle
            border.color: slider.visualFocus ? Theme.accentText : Theme.accent
            border.width: 2
        }
    }
}
