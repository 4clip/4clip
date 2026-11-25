import QtQuick
import QtQuick.Layouts

import FourclipUi

// Parear app mobile (mockup ApiWebsocket): "Gerar código" cria um código de 6 dígitos que vale
// por 5 minutos e uma vez só, mostrado também num QR com o endereço; o app 4clip Remoto lê o QR
// (ou o operador digita o código), manda o código pelo WebSocket e recebe um token com as
// permissões do modelo "App mobile". Precisa do servidor WebSocket ligado.
ApiCard {
    id: card

    required property ApiController api
    readonly property ApiPairing pairing: api.pairing
    readonly property int qrSize: 200
    readonly property ApiPermissionLabels labels: ApiPermissionLabels {}
    // O código só serve com o WebSocket ligado; desligado, o cartão diz por quê.
    readonly property bool showCode: pairing.active && api.webSocketRunning

    title: qsTr("Parear app mobile")
    description: qsTr("No app 4clip Remoto, toque em “Conectar” e aponte a câmera para o código.")
    contentSpacing: 12

    // "4:32"
    function clock(seconds) {
        return qsTr("%1:%2").arg(Math.floor(seconds / 60)).arg(String(seconds % 60).padStart(2, "0"))
    }

    // O anúncio na rede (mDNS) não foi confirmado: o app não acha o 4clip em "Na rede". No macOS
    // é a permissão Rede local negada; o texto diz onde ligar.
    WarningNote {
        Layout.fillWidth: true
        visible: card.api.announcementUnconfirmed && card.api.webSocketRunning
        text: Qt.platform.os === "osx"
            ? qsTr("O macOS não deixou o 4clip aparecer na rede. Ligue o 4clip em Ajustes do Sistema › Privacidade e Segurança › Rede local. O QR e o código continuam funcionando.")
            : qsTr("O sistema não confirmou o anúncio do 4clip na rede, e o app pode não achá-lo em “Na rede”. O QR e o código continuam funcionando.")
    }

    // O QR leva o link fourclip://pair?... (App.api.pairing.link); some quando o código vence ou o
    // WebSocket desliga. Preto sobre branco nos dois temas: leitores de QR não leem invertido.
    Rectangle {
        Layout.alignment: Qt.AlignHCenter
        implicitWidth: card.qrSize
        implicitHeight: card.qrSize
        visible: card.showCode && card.pairing.link.length > 0
        radius: Theme.radiusControl
        color: "white"
        border.color: Theme.fieldBorder // no tema claro o cartão também é branco
        Accessible.role: Accessible.Graphic
        Accessible.name: qsTr("QR code de pareamento, código %1, endereço %2").arg(card.pairing.code)
            .arg(card.api.webSocketAddress)

        QrCodeView {
            anchors.fill: parent
            anchors.margins: 4
            text: card.pairing.link
        }
    }

    // Sem link com o código valendo: o computador não tem rede (só o endereço local).
    CenteredText {
        visible: card.showCode && card.pairing.link.length === 0
        text: qsTr("Sem rede: conecte o computador ao Wi-Fi ou ao cabo de rede para o celular achar o 4clip.")
        color: Theme.warningText
    }

    ColumnLayout {
        Layout.alignment: Qt.AlignHCenter
        Layout.fillWidth: true
        visible: card.showCode
        spacing: 4

        CenteredText { text: qsTr("Ou digite o código"); font.pixelSize: 12 }
        CenteredText {
            text: card.pairing.code
            color: Theme.text
            font.family: Theme.mono
            font.pixelSize: 26
            font.weight: Font.DemiBold
            font.letterSpacing: 4
            Accessible.name: qsTr("Código de pareamento %1").arg(card.pairing.code)
        }
        CenteredText {
            text: card.api.webSocketAddress
            color: Theme.textButton
            font.family: Theme.mono
        }
        CenteredText {
            // O modelo "App mobile" é fixo (não há um token com esse nome para editar).
            text: qsTr("Válido por %1 minutos · o aparelho recebe %2").arg(card.pairing.validMinutes)
                .arg(card.labels.list(card.pairing.permissions))
        }
        CenteredText {
            text: qsTr("Expira em %1").arg(card.clock(card.pairing.secondsLeft))
            color: card.pairing.secondsLeft <= 30 ? Theme.warningText : Theme.textSecondary
        }
    }

    CenteredText {
        Layout.fillWidth: true
        visible: !card.showCode
        text: !card.api.webSocketRunning ? qsTr("Ligue o servidor WebSocket para parear um aparelho.")
            : card.pairing.pairedName.length > 0 ? qsTr("%1 pareado. Gere outro código para o próximo aparelho.").arg(card.pairing.pairedName)
            : card.pairing.expired ? qsTr("O código venceu sem ser usado.")
            : qsTr("Gere um código e digite no app 4clip Remoto.")
        color: card.pairing.pairedName.length > 0 && card.api.webSocketRunning ? Theme.success : Theme.textSecondary
    }

    TButton {
        Layout.alignment: Qt.AlignHCenter
        implicitHeight: 36
        enabled: card.api.webSocketRunning
        text: card.showCode ? qsTr("Gerar outro código") : qsTr("Gerar código")
        onClicked: card.pairing.generate()
    }

    component CenteredText: Text {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignHCenter
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }
}
