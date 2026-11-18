import QtQuick
import QtQuick.Layouts

// Faixa amarela de um arquivo que sumiu (mockup PresetsHome): qual input, onde o arquivo
// estava e "Localizar…". Quem escolhe o arquivo novo e troca o caminho é a tela que a usa.
Rectangle {
    id: notice

    // Título já pronto ("Input faltando: 4 · Vinheta"), arquivo e pasta onde ele estava.
    property string title
    property string fileName
    property string folder
    signal locateRequested

    implicitHeight: Math.max(56, body.implicitHeight + 20)
    radius: Theme.radiusControl
    color: Theme.warningBg
    border.color: Theme.warningBorder
    Accessible.role: Accessible.AlertMessage
    Accessible.name: notice.title

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        spacing: 12

        Text {
            text: "⚠"
            color: Theme.warningText
            font.pixelSize: 16
        }

        ColumnLayout {
            id: body
            Layout.fillWidth: true
            spacing: 2

            Text {
                Layout.fillWidth: true
                text: notice.title
                color: Theme.warningText
                font.family: Theme.sans
                font.pixelSize: 13
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }
            Text {
                Layout.fillWidth: true
                // RichText: o StyledText não troca a família da fonte.
                textFormat: Text.RichText
                text: qsTr("O arquivo %1 não está mais em %2. Ele foi movido ou apagado.")
                      .arg(notice.mono(notice.fileName)).arg(notice.mono(notice.folder))
                color: Theme.textButton
                font.family: Theme.sans
                font.pixelSize: 12
                wrapMode: Text.WrapAtWordBoundaryOrAnywhere
            }
        }

        TButton {
            implicitHeight: 36
            text: qsTr("Localizar…")
            Accessible.description: qsTr("Escolher onde está %1 agora").arg(notice.fileName)
            onClicked: notice.locateRequested()
        }
    }

    // Nome de arquivo e pasta em fonte mono, sem deixar o texto virar HTML.
    function mono(text) {
        const escaped = text.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;")
        return "<span style=\"font-family:'" + Theme.mono + "'\">" + escaped + "</span>"
    }
}
