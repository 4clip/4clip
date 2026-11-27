import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Shapes

// Faixa "+ Canal" no fim do mixer (borda tracejada, como o "+" de Gerenciar abas). Com o mixer
// só com o Master, fica larga e diz "Adicionar canal". No limite de canais, desligada.
Item {
    id: root

    // Só o Master no mixer: a faixa vira o convite para o primeiro canal.
    property bool alone: false
    signal clicked

    readonly property bool canAdd: App.audioChannels.canAdd

    implicitWidth: alone ? 64 : 44

    Rectangle {
        anchors.fill: parent
        radius: 6
        color: hover.hovered && root.canAdd ? Theme.button : "transparent"
    }

    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: Theme.fieldBorder
            strokeWidth: 1
            strokeStyle: ShapePath.DashLine
            dashPattern: [4, 3]
            fillColor: "transparent"
            PathRectangle {
                x: 0.5
                y: 0.5
                width: root.width - 1
                height: root.height - 1
                radius: 6
            }
        }
    }

    Column {
        anchors.centerIn: parent
        spacing: 6
        opacity: root.canAdd ? 1 : 0.45

        LineIcon {
            anchors.horizontalCenter: parent.horizontalCenter
            size: 16
            color: Theme.textSecondary
            // Microfone no convite; "+" na faixa estreita.
            path: root.alone ? "M12 3a3 3 0 0 0-3 3v6a3 3 0 0 0 6 0V6a3 3 0 0 0-3-3zM5 11a7 7 0 0 0 14 0M12 18v3"
                             : "M12 5v14M5 12h14"
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            width: root.width - 8
            text: root.alone ? qsTr("Adicionar canal") : qsTr("Canal")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }
    }

    HoverHandler {
        id: hover
        cursorShape: root.canAdd ? Qt.PointingHandCursor : Qt.ArrowCursor
    }
    TapHandler {
        enabled: root.canAdd
        onTapped: root.clicked()
    }

    activeFocusOnTab: true
    Keys.onSpacePressed: if (canAdd) clicked()
    Keys.onReturnPressed: if (canAdd) clicked()
    Accessible.role: Accessible.Button
    Accessible.name: qsTr("Adicionar canal de áudio")
    Accessible.onPressAction: if (canAdd) clicked()

    ToolTip.visible: hover.hovered
    ToolTip.delay: 500
    ToolTip.text: canAdd ? qsTr("Adicionar canal: microfone, mesa de som ou interface")
                         : qsTr("Limite de %n canais. Remova um canal para adicionar outro.", "", App.audioChannels.maxChannels)

    Rectangle {
        anchors.fill: parent
        radius: 6
        color: "transparent"
        visible: root.activeFocus
        border.width: 2
        border.color: Theme.accentText
    }
}
