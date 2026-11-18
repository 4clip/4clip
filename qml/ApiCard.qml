import QtQuick
import QtQuick.Layouts

// Cartão de Configurações › API e WebSocket (mockup ApiWebsocket): título em negrito, status
// do servidor ao lado (ponto colorido), descrição e, se `switchable`, o interruptor à direita.
// O conteúdo vai abaixo e some quando `expanded` é falso.
Rectangle {
    id: card

    property string title
    property string description: ""
    // Texto do status vindo do controlador; vazio esconde o selo.
    property string status: ""
    // running: servidor ouvindo (verde). Ligado sem ouvir é erro (amarelo); desligado, cinza.
    property bool running: false
    property bool switchable: false
    property bool checked: false
    property bool expanded: true
    property int contentSpacing: 14
    default property alias content: body.data
    // Peças extras à direita do título (ex.: selo de contagem), antes do interruptor.
    property alias trailing: extra.data
    signal toggled(bool checked)

    readonly property color statusInk: running ? Theme.success : (checked ? Theme.warningText : Theme.textSecondary)
    readonly property color statusDot: running ? Theme.preview : (checked ? Theme.warning : Theme.neutralDot)

    implicitHeight: column.implicitHeight + 32
    radius: Theme.radiusCard
    color: Theme.card
    border.color: Theme.cardBorder
    Accessible.role: Accessible.Grouping
    Accessible.name: title

    ColumnLayout {
        id: column
        x: 16
        y: 16
        width: parent.width - 32
        spacing: card.contentSpacing

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                // Título e status na mesma linha; título longo (o do obs-websocket) empurra o
                // status para a linha de baixo em vez de cortá-lo.
                Flow {
                    id: titleFlow
                    Layout.fillWidth: true
                    spacing: 8

                    Text {
                        id: titleText
                        width: Math.min(implicitWidth, titleFlow.width)
                        text: card.title
                        color: Theme.text
                        font.family: Theme.sans
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                        wrapMode: Text.WordWrap
                    }
                    Row {
                        visible: card.status.length > 0
                        // A altura de uma linha do título: o status fica centrado nela.
                        height: titleText.contentHeight / Math.max(1, titleText.lineCount)
                        spacing: 8

                        Rectangle {
                            anchors.verticalCenter: parent.verticalCenter
                            width: 7
                            height: 7
                            radius: 4
                            color: card.statusDot
                        }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            width: Math.min(implicitWidth, titleFlow.width - 15)
                            text: card.status
                            color: card.statusInk
                            font.family: Theme.sans
                            font.pixelSize: 12
                            font.weight: Font.DemiBold
                            elide: Text.ElideRight
                            Accessible.role: Accessible.StaticText
                            Accessible.name: qsTr("Status: %1").arg(card.status)
                        }
                    }
                }
                Text {
                    Layout.fillWidth: true
                    visible: card.description.length > 0
                    text: card.description
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 12
                    lineHeight: 1.2
                    wrapMode: Text.WordWrap
                }
            }

            RowLayout {
                id: extra
                spacing: 8
            }

            TSwitch {
                visible: card.switchable
                checked: card.checked
                Accessible.name: card.title
                onToggled: card.toggled(checked)
            }
        }

        ColumnLayout {
            id: body
            Layout.fillWidth: true
            // Um layout não passa da largura dos filhos que não preenchem; sem isto, peças
            // centralizadas (Layout.alignment) ficariam presas à esquerda.
            Layout.maximumWidth: Number.POSITIVE_INFINITY
            visible: card.expanded
            spacing: card.contentSpacing
        }
    }
}
