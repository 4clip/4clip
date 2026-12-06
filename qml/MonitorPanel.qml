import QtQuick
import QtQuick.Layouts

// Monitor com cabeçalho (PREVIEW / PROGRAM), quadro 16:9 e legenda.
ColumnLayout {
    id: root

    property string label
    property color tone
    property string title
    property string caption
    property string badge: ""
    property real frameWidth: 320
    default property alias content: frame.data
    // Barra sob a legenda (controles de mídia, estado da saída).
    property alias footer: footerHolder.data
    // Faixa baixa: sem a legenda (o título já diz o input) e com menos espaço entre as partes;
    // a altura vai para o quadro.
    property bool compact: false

    spacing: compact ? 4 : 6

    // Altura de tudo menos o quadro (título, legenda e barras de baixo).
    readonly property real chromeHeight: header.implicitHeight + (captionText.visible ? captionText.implicitHeight + spacing : 0)
                                         + footerHolder.implicitHeight + spacing * 2

    RowLayout {
        id: header
        Layout.fillWidth: true
        spacing: 8

        Rectangle {
            Layout.preferredWidth: 8
            Layout.preferredHeight: 8
            radius: 4
            color: root.tone
        }

        Text {
            text: root.label
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11
            font.weight: Font.Bold
            font.letterSpacing: 1.2
        }

        Rectangle {
            visible: root.badge.length > 0
            Layout.preferredHeight: 18
            Layout.preferredWidth: badgeText.implicitWidth + 12
            radius: 4
            color: Theme.selected
            border.color: Theme.accent
            Text {
                id: badgeText
                anchors.centerIn: parent
                text: root.badge
                color: Theme.accentTextStrong
                font.family: Theme.sans
                font.pixelSize: 10
                font.weight: Font.Bold
                font.letterSpacing: 0.6
            }
        }

        Item { Layout.fillWidth: true }

        Text {
            text: root.title
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 13
            font.weight: Font.DemiBold
            elide: Text.ElideRight
            Layout.maximumWidth: root.width * 0.6
        }
    }

    // Largura vem de fora (frameWidth): calcular a altura pela largura que o próprio
    // layout atribui cria um ciclo de rearranjo.
    Rectangle {
        Layout.preferredWidth: root.frameWidth
        Layout.preferredHeight: Math.round(root.frameWidth * 9 / 16)
        radius: 4
        color: Theme.video
        border.color: root.tone
        border.width: 2

        Item {
            id: frame
            anchors.fill: parent
            anchors.margins: 2
            clip: true
        }
    }

    Text {
        id: captionText
        visible: !root.compact
        text: root.caption
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        elide: Text.ElideRight
        Layout.fillWidth: true
    }

    ColumnLayout {
        id: footerHolder
        Layout.fillWidth: true
        spacing: 0
    }
}
