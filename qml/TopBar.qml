import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Barra superior: marca, preset aberto, estatísticas do motor e status REC / AO VIVO.
Rectangle {
    id: root

    property string savedAt: ""
    signal presetsRequested
    signal savePresetRequested
    signal aboutRequested

    implicitHeight: 48
    radius: Theme.radiusCard
    color: Theme.panel
    border.color: Theme.panelBorder

    component Stat: Row {
        property string label
        property string value
        spacing: 6
        Text {
            text: parent.label
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11
            font.weight: Font.DemiBold
            anchors.verticalCenter: parent.verticalCenter
        }
        Text {
            text: parent.value
            color: Theme.text
            font.family: Theme.mono
            font.pixelSize: 12
            font.weight: Font.DemiBold
            anchors.verticalCenter: parent.verticalCenter
        }
    }

    component StatusPill: Rectangle {
        id: pill
        property string label
        property string time
        property bool active
        implicitWidth: pillRow.implicitWidth + 20
        implicitHeight: 28
        radius: 14
        color: active ? Theme.dangerBg : Theme.button
        border.color: active ? Theme.program : Theme.fieldBorder
        Row {
            id: pillRow
            anchors.centerIn: parent
            spacing: 7
            Rectangle {
                width: 8; height: 8; radius: 4
                anchors.verticalCenter: parent.verticalCenter
                color: pill.active ? Theme.program : Theme.textTertiary
            }
            Text {
                text: pill.label
                color: pill.active ? Theme.liveText : Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 11
                font.weight: Font.Bold
                anchors.verticalCenter: parent.verticalCenter
            }
            Text {
                text: pill.time
                color: pill.active ? Theme.liveText : Theme.textTertiary
                font.family: Theme.mono
                font.pixelSize: 12
                font.weight: Font.DemiBold
                anchors.verticalCenter: parent.verticalCenter
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: 10
        spacing: 10

        // Marca: abre "Sobre o 4clip".
        AbstractButton {
            id: brand
            Layout.preferredHeight: 36
            Layout.leftMargin: -6
            implicitWidth: brandRow.implicitWidth + 16
            Accessible.name: qsTr("Sobre o 4clip")
            onClicked: root.aboutRequested()

            background: Rectangle {
                radius: Theme.radiusControl
                color: brand.hovered || brand.visualFocus ? Theme.button : "transparent"
            }
            contentItem: Item {
                Row {
                    id: brandRow
                    anchors.centerIn: parent
                    spacing: 9
                    BrandMark {
                        anchors.verticalCenter: parent.verticalCenter
                        markHeight: 17
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: "4clip"
                        color: Theme.text
                        font.family: Theme.sans
                        font.pixelSize: 15
                        font.weight: Font.Bold
                    }
                }
            }
        }

        TButton {
            implicitHeight: 30
            textSize: 12
            text: App.projectName + "  ▾"
            Accessible.name: qsTr("Presets: %1").arg(App.projectName)
            onClicked: root.presetsRequested()
        }

        TButton {
            implicitHeight: 30
            textSize: 12
            text: qsTr("Salvar preset")
            onClicked: root.savePresetRequested()
        }

        Text {
            visible: root.savedAt.length > 0
            text: qsTr("Salvo às %1").arg(root.savedAt)
            color: Theme.success
            font.family: Theme.sans
            font.pixelSize: 12
        }

        // Só o formato (como no mockup); o motor fica na tela Sobre. O rodapé também mostra o
        // formato, mas lá ele é o primeiro a sumir quando a janela é estreita.
        Text {
            text: App.formatLabel
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
        }

        Item { Layout.fillWidth: true }

        UpdateChip { onClicked: updateHost.open() }

        Stat { label: "FPS"; value: App.stats.fps.toFixed(2) }
        Stat { label: "Render"; value: App.stats.renderMs.toFixed(1) + " ms" }
        Stat { label: "CPU"; value: Math.round(App.stats.cpu) + "%" }
        Stat { label: "GPU"; value: App.stats.gpu < 0 ? "—" : Math.round(App.stats.gpu) + "%" }

        StatusPill { label: "REC"; time: App.output.recordingTime; active: App.output.recording }
        StatusPill { label: qsTr("AO VIVO"); time: App.output.streamingTime; active: App.output.streaming }
    }

    UpdateHost { id: updateHost }

    Connections {
        target: App.presets
        function onSaved() {
            root.savedAt = Qt.formatTime(new Date(), "HH:mm")
        }
    }

    // Sem passo: o TourOverlay põe a faixa do modo treino logo abaixo desta barra.
    TourTarget { name: "topBar"; item: root }
}
