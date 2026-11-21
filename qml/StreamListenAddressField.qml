pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// "Escutar em" do SRT listener (AddNetwork.dc.html, seção Endereço): todas as interfaces ou uma
// rede deste computador. O endereço escolhido vai para settings.url (StreamUrls.withListenHost).
// As redes aparecem pelo nome que o operador reconhece (Wi-Fi, Ethernet). Um endereço salvo que
// não está em nenhuma rede agora (preset de outro computador) continua na lista, marcado, para o
// operador ver e trocar. A lista é lida de novo de tempos em tempos (o
// Wi-Fi pode trocar com o diálogo aberto), só com ela fechada.
FormField {
    id: root

    property InputDraftState form
    readonly property string url: form ? form.setting("url", "") : ""
    property var choices: StreamUrls.listenChoices(url)

    function choiceName(choice) {
        if (choice.address === "")
            return qsTr("Todas as interfaces (0.0.0.0)")
        if (!choice.present)
            return qsTr("%1 (não encontrada)").arg(choice.address)
        if (choice.name === "")
            return choice.address // endereço salvo fora da lista da rede local (loopback, VPN, nome)
        return qsTr("%1 · %2").arg(choice.name, choice.address)
    }

    label: qsTr("Escutar em")

    onUrlChanged: choices = StreamUrls.listenChoices(url)

    Timer {
        interval: 5000
        repeat: true
        running: root.visible && !combo.popup.visible
        onTriggered: root.choices = StreamUrls.listenChoices(root.url)
    }

    TComboBox {
        id: combo
        Layout.fillWidth: true
        model: root.choices.map(choice => ({ id: choice.address, name: root.choiceName(choice) }))
        currentIndex: count > 0 ? indexOfValue(StreamUrls.listenHostOf(root.url)) : -1
        Accessible.name: qsTr("Escutar em")
        onActivated: index => root.form.setSetting("url", StreamUrls.withListenHost(root.url, valueAt(index)))
    }
}
