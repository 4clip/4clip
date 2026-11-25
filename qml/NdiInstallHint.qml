import QtQuick
import QtQuick.Layouts

// Abaixo da tabela de Saídas quando o destino NDI está indisponível por falta do NDI (ou por
// versão antiga): diz o que instalar e abre a página oficial. O 4clip só procura o NDI ao abrir,
// por isso o texto pede para abrir de novo depois de instalar.
Rectangle {
    id: hint

    readonly property url downloadUrl: "https://ndi.video/tools/"

    implicitHeight: row.implicitHeight + 20
    radius: Theme.radiusControl
    color: Theme.panel
    border.color: Theme.cardBorder
    Accessible.role: Accessible.StaticText
    Accessible.name: message.text

    RowLayout {
        id: row
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 8
        spacing: 10

        Text {
            id: message
            Layout.fillWidth: true
            text: qsTr("Para mandar vídeo pela rede em NDI, instale o NDI Tools (gratuito) e abra o 4clip de novo.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
        TButton {
            implicitHeight: 36
            textSize: 12
            text: qsTr("Baixar o NDI Tools")
            onClicked: Qt.openUrlExternally(hint.downloadUrl)
        }
    }
}
