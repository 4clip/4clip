import QtQuick
import QtQuick.Layouts

// Linha com título (dica no ícone "i") e interruptor à direita, padrão das configurações do mockup.
// `status`: o que o operador precisa ver sem procurar (dica do mockup, qual preset abre), embaixo
// do título; `statusIsWarning` o pinta como aviso.
Rectangle {
    id: row

    property string title
    property string info: ""
    property string status: ""
    property bool statusIsWarning: false
    // Estado em fonte mono (contagens e tamanhos, como o "empacotar mídias" do mockup).
    property bool statusMono: false
    property color statusColor: statusIsWarning ? Theme.warning : Theme.textSecondary
    property bool checked: false
    signal toggled(bool checked)

    // A altura segue o título: o interruptor (36 px de alvo) cabe nos 44 px sem aumentar a linha.
    implicitHeight: Math.max(44, label.implicitHeight + 20)
    radius: Theme.radiusControl
    color: Theme.card
    border.color: Theme.cardBorder

    RowLayout {
        id: content
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        spacing: 12

        ColumnLayout {
            id: label
            Layout.fillWidth: true
            spacing: 2

            RowLayout {
                Layout.fillWidth: true
                spacing: 6

                Text {
                    text: row.title
                    color: Theme.text
                    font.family: Theme.sans
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                }
                InfoTip {
                    visible: row.info.length > 0
                    text: row.info
                }
                Item { Layout.fillWidth: true }
            }
            Text {
                Layout.fillWidth: true
                visible: row.status.length > 0
                text: row.status
                color: row.statusColor
                font.family: row.statusMono ? Theme.mono : Theme.sans
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
        }

        TSwitch {
            Layout.preferredWidth: 40
            checked: row.checked
            Accessible.name: row.title
            onToggled: {
                row.toggled(checked)
                // Volta a seguir a propriedade: o controlador pode recusar a troca (algo no ar).
                checked = Qt.binding(() => row.checked)
            }
        }
    }
}
