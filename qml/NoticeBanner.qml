import QtQuick
import QtQuick.Layouts

// Aviso curto que não é falha (App.notice, ex.: "Replay salvo: arquivo.mp4"). Some sozinho.
Rectangle {
    id: root

    readonly property int visibleMs: 5000

    // Lido pela StatusBanners: `visible` de um filho é falso enquanto a faixa está escondida.
    readonly property bool wanted: App.notice.length > 0
    visible: wanted
    implicitHeight: visible ? row.implicitHeight + 16 : 0
    radius: Theme.radiusControl
    color: Theme.selected
    border.color: Theme.accent

    Accessible.role: Accessible.AlertMessage
    Accessible.name: App.notice

    Timer {
        id: hideTimer
        interval: root.visibleMs
        onTriggered: App.dismissNotice()
    }
    // Um aviso novo (outro replay salvo) fica o tempo todo de novo.
    Connections {
        target: App
        function onNoticeChanged() {
            if (App.notice.length > 0)
                hideTimer.restart()
        }
    }

    RowLayout {
        id: row
        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: 8
        spacing: 12

        Text {
            Layout.fillWidth: true
            text: App.notice
            color: Theme.accentTextStrong
            font.family: Theme.sans
            font.pixelSize: 13
            elide: Text.ElideMiddle
        }

        TButton {
            implicitHeight: 30
            textSize: 12
            text: qsTr("Fechar")
            fill: "transparent"
            stroke: Theme.accent
            ink: Theme.accentTextStrong
            Accessible.name: qsTr("Fechar aviso")
            onClicked: App.dismissNotice()
        }
    }
}
