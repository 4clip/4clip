import QtQuick
import QtQuick.Layouts

// Lado da marca da tela de assinatura (como o das telas de entrada da conta): logo, uma frase curta
// e o mini switcher das boas-vindas. Só ilustração: nada aqui é clicável nem lido pelo leitor de tela.
Rectangle {
    id: panel

    implicitHeight: content.implicitHeight + 2 * content.anchors.margins
    color: Theme.window
    radius: Theme.radiusWindow
    clip: true
    Accessible.ignored: true

    // Brilho de program no canto, como o da conta.
    Rectangle {
        width: panel.width * 1.2
        height: width
        x: -width * 0.45
        y: -height * 0.55
        radius: width / 2
        color: Theme.program
        opacity: 0.045
    }

    ColumnLayout {
        id: content
        anchors.fill: parent
        anchors.margins: 32
        spacing: 20

        RowLayout {
            spacing: 10
            BrandMark { markHeight: 22 }
            Text {
                text: "4clip"
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 20
                font.weight: Font.Bold
            }
        }

        Item { Layout.fillHeight: true }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2
            Text {
                Layout.fillWidth: true
                text: qsTr("Do preview ao ar,")
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 28
                font.weight: Font.DemiBold
                wrapMode: Text.WordWrap
            }
            Text {
                Layout.fillWidth: true
                text: qsTr("sem susto.")
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 28
                font.weight: Font.DemiBold
                wrapMode: Text.WordWrap
            }
        }
        Text {
            Layout.fillWidth: true
            text: qsTr("Câmeras, letras, slides e transmissão numa tela só.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 14
            wrapMode: Text.WordWrap
        }

        // O mini switcher tem 548 px de desenho e encolhe para caber no painel.
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: art.implicitHeight * art.scale
            WelcomeArtSwitcher {
                id: art
                width: 548
                scale: Math.min(1, parent.width / width)
                transformOrigin: Item.TopLeft
            }
        }

        Item { Layout.fillHeight: true }

        Text {
            text: "4clip.io"
            color: Theme.textTertiary
            font.family: Theme.sans
            font.pixelSize: 12
        }
    }
}
