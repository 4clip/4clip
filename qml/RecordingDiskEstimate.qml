import QtQuick
import QtQuick.Layouts

// "Cabe aproximadamente N h" do espaço em disco, na cor da faixa que o C++ calcula
// (App.recording.disk.level: "low" < 4 h, "some" < 12 h, "plenty").
Rectangle {
    id: box

    property real hours: 0
    property string level: "plenty"

    readonly property bool low: level === "low"
    readonly property bool some: level === "some"

    implicitHeight: column.implicitHeight + 20
    radius: Theme.radiusControl
    color: low ? Theme.dangerBg : some ? Theme.warningBg : Theme.successBg
    border.color: low ? Theme.dangerBorder : some ? Theme.warningBorder : Theme.successBorder

    ColumnLayout {
        id: column
        x: 12
        y: 10
        width: parent.width - 24
        spacing: 2

        Text {
            text: qsTr("Cabe aproximadamente")
            color: Theme.textButton
            font.family: Theme.sans
            font.pixelSize: 12
        }
        Text {
            text: qsTr("%1 h").arg(Number(box.hours).toLocaleString(Qt.locale(), "f", box.hours >= 100 ? 0 : 1))
            color: box.low ? Theme.dangerText : box.some ? Theme.warningText : Theme.success
            font.family: Theme.mono
            font.pixelSize: 22
            font.weight: Font.DemiBold
        }
        Text {
            Layout.fillWidth: true
            text: box.low ? qsTr("Pouco para um evento longo. Desligue ISOs ou use outro disco.")
                : box.some ? qsTr("Dá para alguns eventos. Copie as gravações para o HD externo toda semana.")
                           : qsTr("Sobra espaço para vários eventos antes de limpar.")
            color: Theme.textButton
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
    }
}
