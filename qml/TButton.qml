import QtQuick
import QtQuick.Controls.Basic

// Botão padrão do Take. Cores por propriedade para cobrir os estados do switcher
// (program, preview, ativo, perigo) sem duplicar o componente.
Button {
    id: control

    property color fill: Theme.button
    property color stroke: Theme.fieldBorder
    property color ink: Theme.text
    property color subInk: Theme.textSecondary
    property string subtitle: ""
    property bool alignLeft: false
    property int textSize: 13

    implicitHeight: 44
    leftPadding: 14
    rightPadding: 14
    topPadding: 0
    bottomPadding: 0
    hoverEnabled: true
    focusPolicy: Qt.TabFocus
    opacity: enabled ? 1.0 : 0.45

    font.family: Theme.sans
    font.pixelSize: textSize
    font.weight: Font.DemiBold

    background: Rectangle {
        radius: Theme.radiusControl
        color: control.fill
        border.width: control.visualFocus ? 2 : 1
        border.color: control.visualFocus ? Theme.accentText : control.stroke

        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: "#FFFFFF"
            opacity: control.down ? 0.10 : (control.hovered && control.enabled ? 0.05 : 0.0)
        }
    }

    contentItem: Item {
        implicitWidth: Math.max(titleText.implicitWidth, subtitleText.visible ? subtitleText.implicitWidth : 0)
        implicitHeight: labels.implicitHeight

        // A largura de cada texto vem do próprio texto (limitada ao espaço do botão),
        // nunca da coluna: amarrar as duas cria um ciclo que zera a largura.
        Column {
            id: labels
            anchors.verticalCenter: parent.verticalCenter
            x: control.alignLeft ? 0 : Math.round((parent.width - width) / 2)
            spacing: 1

            Text {
                id: titleText
                anchors.horizontalCenter: control.alignLeft ? undefined : parent.horizontalCenter
                width: Math.min(implicitWidth, control.availableWidth)
                text: control.text
                color: control.ink
                font: control.font
                elide: Text.ElideRight
            }

            Text {
                id: subtitleText
                visible: control.subtitle.length > 0
                anchors.horizontalCenter: control.alignLeft ? undefined : parent.horizontalCenter
                width: Math.min(implicitWidth, control.availableWidth)
                text: control.subtitle
                color: control.subInk
                font.family: Theme.sans
                font.pixelSize: 11
                elide: Text.ElideRight
            }
        }
    }
}
