import QtQuick
import QtQuick.Layouts

// Formulário do input NDI (AddNetwork.dc.html, aba NDI): a fonte na rede, a largura de banda e as
// opções. Fica no item "NDI" do trilho, e não como aba dentro do Stream como no mockup: o Stream
// (SRT, RTMP) já é um tipo separado. As configurações vão em settings (ver NdiSource).
ColumnLayout {
    id: root

    property InputDraftState form

    spacing: 20

    // Procura fontes só enquanto o formulário está na tela: o diálogo fechado ou o painel
    // escondido deixam este item invisível e ele solta a procura. O controlador conta quem olha
    // (o painel de propriedades e o "Adicionar input" ao mesmo tempo) e só desliga com o último.
    property bool watching: false

    function watchSources() {
        if (root.watching === root.visible)
            return
        root.watching = root.visible
        if (root.watching)
            App.ndiSources.watch()
        else
            App.ndiSources.unwatch()
    }
    onVisibleChanged: watchSources()
    Component.onCompleted: watchSources()
    Component.onDestruction: {
        if (root.watching)
            App.ndiSources.unwatch()
    }

    // Só nas propriedades (input já adicionado): o sinal agora e "Reconectar".
    StreamSignalStatus {
        visible: root.form.inputId >= 0
        Layout.fillWidth: true
        inputId: root.form.inputId
    }

    NdiSourceList {
        Layout.fillWidth: true
        form: root.form
    }

    NdiBandwidthChoice {
        Layout.fillWidth: true
        form: root.form
    }

    ColumnLayout {
        Layout.fillWidth: true
        spacing: 10

        TSwitchRow {
            Layout.fillWidth: true
            title: qsTr("Receber o áudio da fonte")
            info: qsTr("Desligue se o som vem da mesa de som")
            checked: root.form.setting("receiveAudio", true)
            onToggled: on => root.form.setSetting("receiveAudio", on)
        }

        TSwitchRow {
            Layout.fillWidth: true
            title: qsTr("Enviar tally para a câmera")
            info: qsTr("A luz vermelha da câmera acende quando ela está no ar")
            checked: root.form.setting("tally", true)
            onToggled: on => root.form.setSetting("tally", on)
        }

        // Etapa futura: a procura ainda não recebe IPs extras (extraIps do NDI, para câmeras em
        // outra sub-rede ou com o NDI Discovery Server). Fica visível, como no mockup, e desligada.
        FormField {
            Layout.fillWidth: true
            enabled: false
            opacity: enabled ? 1 : 0.45 // desligado como os outros campos (TButton, SettingsNav)
            label: qsTr("Procurar também nestes IPs (opcional)")
            info: qsTr("Use se a câmera está em outra rede (outro roteador ou VLAN) e não aparece na lista.")

            TTextField {
                Layout.fillWidth: true
                mono: true
                placeholderText: qsTr("Ex.: 192.168.1.30, 10.0.0.12")
                Accessible.name: qsTr("Procurar também nestes IPs")
            }
        }
    }
}
