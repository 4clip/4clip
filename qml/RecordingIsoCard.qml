pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// MultiCorder (ISO) em Configurações › Gravação (design/mockup/Recording): qualidade, inputs
// marcados e "junto com a gravação". As marcas e as contas ficam no C++ (App.multiCorder,
// App.recording); input só de áudio grava WAV, com a taxa do WAV na linha.
SettingsCard {
    id: card

    readonly property var settings: App.recording.settings
    readonly property int marked: App.multiCorder.markedCount

    title: qsTr("MultiCorder (ISO)")
    description: qsTr("Grava cada input marcado em seu próprio arquivo, sem transições nem textos. Ideal para editar a pregação depois.")

    function number(value) {
        return Number(value).toLocaleString(Qt.locale(), "f", 1)
    }

    FormField {
        Layout.fillWidth: true
        label: qsTr("Qualidade dos arquivos ISO")

        TComboBox {
            Layout.fillWidth: true
            model: [{ id: "program", name: qsTr("Igual à gravação do program") },
                    { id: "proresProxy", name: qsTr("Edição · ProRes 422 Proxy") }]
            currentIndex: count > 0 ? indexOfValue(card.settings.isoQuality) : -1
            Accessible.name: qsTr("Qualidade dos arquivos ISO")
            onActivated: App.recording.update({ isoQuality: currentValue })
        }
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: list.implicitHeight
        radius: Theme.radiusControl
        color: "transparent"
        border.color: Theme.cardBorder
        clip: true

        ColumnLayout {
            id: list
            width: parent.width
            spacing: 0

            Repeater {
                model: App.multiCorder.inputs
                RecordingIsoRow {
                    required property var modelData
                    Layout.fillWidth: true
                    input: modelData
                    gigabytesPerHour: modelData.audioOnly === true ? App.recording.wavGigabytesPerHour
                                                                   : App.recording.isoGigabytesPerInput
                }
            }

            Text {
                Layout.fillWidth: true
                Layout.margins: 12
                visible: App.multiCorder.inputs.length === 0
                text: qsTr("Este preset não tem inputs para gravar em separado.")
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 44
                color: Theme.panel

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 64
                    spacing: 12
                    Text {
                        Layout.fillWidth: true
                        text: card.marked === 0 ? qsTr("Nenhum input gravado em separado")
                            : card.marked === 1 ? qsTr("1 input gravado em separado")
                                                : qsTr("%1 inputs gravados em separado").arg(card.marked)
                        color: Theme.text
                        font.family: Theme.sans
                        font.pixelSize: 13
                        font.weight: Font.DemiBold
                    }
                    Text {
                        text: qsTr("%1 GB/h").arg(card.number(App.recording.isoGigabytesPerHour))
                        color: Theme.text
                        font.family: Theme.mono
                        font.pixelSize: 12
                    }
                }
            }
        }
    }

    TSwitchRow {
        Layout.fillWidth: true
        color: Theme.panel
        title: qsTr("Iniciar MultiCorder junto com a gravação")
        status: qsTr("Um clique em REC grava program e ISOs ao mesmo tempo")
        checked: card.settings.isoWithRecording === true
        onToggled: on => App.recording.update({ isoWithRecording: on })
    }
}
