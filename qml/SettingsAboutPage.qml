import QtQuick
import QtQuick.Layouts

// Configurações › Sobre (design/mockup/Updates.dc.html, item 3): versão deste Airo e as
// atualizações deste computador. O diálogo com as notas e as ações abre por updatesRequested.
ColumnLayout {
    id: page

    readonly property var updates: App.updates
    readonly property UpdateTexts texts: UpdateTexts {}
    readonly property bool problem: page.updates.problem !== UpdateController.Problem.None

    signal updatesRequested

    spacing: 16

    SettingsPageHeader {
        Layout.fillWidth: true
        title: qsTr("Sobre")
        description: qsTr("Versão do Airo e atualizações deste computador.")
    }

    SettingsCard {
        Layout.fillWidth: true
        title: qsTr("Atualizações")

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 3

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Airo %1 · %2").arg(page.updates.currentVersion).arg(App.engineName)
                    color: Theme.text
                    font.family: Theme.sans
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                    wrapMode: Text.WordWrap
                }
                Text {
                    Layout.fillWidth: true
                    text: page.problem ? page.texts.problem() : page.texts.status()
                    color: page.problem ? Theme.dangerText
                         : page.updates.state === UpdateController.State.UpToDate
                           || page.updates.state === UpdateController.State.Ready ? Theme.success
                         : page.updates.announce ? Theme.accentText : Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
            }
            TButton {
                visible: page.updates.state !== UpdateController.State.Unavailable
                text: page.updates.announce ? qsTr("Ver a atualização…") : qsTr("Procurar atualizações…")
                onClicked: {
                    if (!page.updates.announce)
                        page.updates.checkNow()
                    page.updatesRequested()
                }
            }
            TButton {
                visible: page.updates.state === UpdateController.State.Unavailable
                text: qsTr("Abrir o site")
                onClicked: Qt.openUrlExternally(page.texts.siteUrl)
            }
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.cardBorder }

        TSwitchRow {
            Layout.fillWidth: true
            enabled: page.updates.state !== UpdateController.State.Unavailable
            opacity: enabled ? 1 : 0.45
            title: qsTr("Procurar atualizações sozinho")
            status: qsTr("Uma vez por dia. Só avisa: baixar e instalar é você quem decide, nunca durante uma transmissão ou gravação.")
            checked: page.updates.autoCheck
            onToggled: on => page.updates.autoCheck = on
        }

        Text {
            Layout.fillWidth: true
            text: qsTr("A procura só lê um arquivo público do site do Airo e envia a versão e o sistema. Nenhum dado do projeto ou da igreja sai do computador.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11.5
            wrapMode: Text.WordWrap
        }
    }
}
