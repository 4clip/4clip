import QtQuick

// Selo com o código HTTP de uma entrega (verde 2xx, vermelho o resto) das telas de Webhooks.
// Sem resposta (tempo esgotado, sem conexão) mostra "—".
Rectangle {
    id: chip

    property int code: 0
    property bool ok: code >= 200 && code < 300

    implicitWidth: label.implicitWidth + 14
    implicitHeight: 22
    radius: 5
    color: ok ? Theme.successBg : Theme.dangerBg
    border.color: ok ? Theme.successBorder : Theme.dangerBorder
    Accessible.role: Accessible.StaticText
    Accessible.name: code > 0 ? qsTr("Código %1").arg(code) : qsTr("Sem resposta")

    Text {
        id: label
        anchors.centerIn: parent
        text: chip.code > 0 ? chip.code : "—"
        color: chip.ok ? Theme.success : Theme.dangerText
        font.family: Theme.mono
        font.pixelSize: 11
        font.weight: Font.DemiBold
    }
}
