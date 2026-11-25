import QtQuick
import QtQuick.Layouts

// Rodapé do UpdateDialog: a ação principal muda com o estado (Baixar, Reiniciar e instalar,
// Tentar de novo) e fica travada quando o App.updates diz que não pode (algo no ar).
RowLayout {
    id: actions

    required property UpdateDialog dialog
    readonly property var updates: App.updates
    readonly property int state: updates.state

    spacing: 8

    TButton {
        Layout.leftMargin: 12
        visible: actions.state === UpdateController.State.Available
        text: qsTr("Pular esta versão")
        fill: "transparent"
        stroke: "transparent"
        ink: Theme.textSecondary
        onClicked: {
            actions.updates.skipVersion()
            actions.dialog.close()
        }
    }
    Item { Layout.fillWidth: true }
    TButton {
        visible: actions.state === UpdateController.State.Available
                 && actions.updates.installBlock !== UpdateController.InstallBlock.None
        text: qsTr("Abrir o site")
        onClicked: Qt.openUrlExternally(actions.dialog.texts.siteUrl)
    }
    TButton {
        text: actions.state === UpdateController.State.Available ? qsTr("Depois")
            : actions.state === UpdateController.State.Downloading ? qsTr("Cancelar")
            : actions.state === UpdateController.State.Ready ? qsTr("Instalar ao fechar")
            : qsTr("Fechar")
        onClicked: {
            if (actions.state === UpdateController.State.Downloading)
                actions.updates.cancelDownload()
            else
                actions.dialog.close()
        }
    }
    TButton {
        Layout.rightMargin: 16
        visible: actions.state !== UpdateController.State.Unavailable
        enabled: actions.state === UpdateController.State.Available ? actions.updates.canDownload
               : actions.state === UpdateController.State.Ready ? actions.updates.canInstall
               : actions.state !== UpdateController.State.Downloading && actions.state !== UpdateController.State.Checking
        opacity: enabled ? 1 : 0.45
        text: actions.state === UpdateController.State.Available ? qsTr("Baixar")
            : actions.state === UpdateController.State.Downloading ? qsTr("Baixando…")
            : actions.state === UpdateController.State.Ready ? qsTr("Reiniciar e instalar")
            : actions.state === UpdateController.State.Checking ? qsTr("Procurando…")
            : qsTr("Procurar de novo")
        fill: Theme.primary
        stroke: Theme.primary
        ink: Theme.textOnPrimary
        onClicked: {
            if (actions.state === UpdateController.State.Available)
                actions.updates.download()
            else if (actions.state === UpdateController.State.Ready)
                actions.updates.installNow()
            else
                actions.updates.checkNow()
        }
    }
}
