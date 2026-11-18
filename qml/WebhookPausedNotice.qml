import QtQuick
import QtQuick.Layouts

// Faixa amarela do webhook pausado sozinho depois de falhas seguidas (mockup Webhooks).
Rectangle {
    id: notice

    property int failures: 3

    implicitHeight: label.implicitHeight + 20
    radius: Theme.radiusControl
    color: Theme.warningBg
    border.color: Theme.warningBorder
    Accessible.role: Accessible.AlertMessage
    Accessible.name: label.text

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        spacing: 10

        Text {
            text: "⚠"
            color: Theme.warningText
            font.pixelSize: 15
        }
        Text {
            id: label
            Layout.fillWidth: true
            text: qsTr("Pausado automaticamente após %1 falhas seguidas. Verifique se o servidor está ligado e reative quando estiver pronto.")
                  .arg(notice.failures)
            color: Theme.warningText
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
    }
}
