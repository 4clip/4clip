import QtQuick
import QtQuick.Layouts

// Faixa de aviso da assinatura no topo (mockup License): só na última semana do teste ou da
// assinatura cancelada, na carência ou perto do limite sem internet. Não abre nada por cima.
Rectangle {
    id: banner

    signal detailsRequested

    readonly property var license: App.license

    // Lido pela StatusBanners: `visible` de um filho é falso enquanto a faixa está escondida.
    readonly property bool wanted: license.enabled && !license.locked && texts.warningText.length > 0
    visible: wanted
    implicitHeight: visible ? row.implicitHeight + 16 : 0
    radius: Theme.radiusControl
    color: Theme.warningBg
    border.color: Theme.warningBorder
    Accessible.role: Accessible.AlertMessage
    Accessible.name: texts.warningText

    LicenseTexts { id: texts }

    RowLayout {
        id: row
        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: 8
        spacing: 12

        Text {
            Layout.fillWidth: true
            text: texts.warningText
            color: Theme.warningText
            font.family: Theme.sans
            font.pixelSize: 13
            elide: Text.ElideRight
        }
        TButton {
            implicitHeight: 36
            text: qsTr("Ver assinatura")
            onClicked: banner.detailsRequested()
        }
    }
}
