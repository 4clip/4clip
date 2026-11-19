pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// "Atalhos prontos" do input Navegador (AddBrowser.dc.html): preenchem endereço, nome, quadros
// e fundo de usos comuns. Os [COLCHETES] do endereço são para o operador trocar; enquanto
// estiverem lá, o C++ (BrowserUrl) não deixa adicionar e diz o que trocar.
FormSection {
    id: root

    property InputDraftState form
    readonly property string url: form.setting("url", "")

    title: qsTr("Atalhos prontos")

    // O endereço digitado não é de nenhum atalho: "Outra página" fica marcado.
    function isChosen(shortcut) {
        const known = shortcuts.some(each => each.url === url)
        return known ? shortcut.url === url : shortcut.custom === true
    }

    function pick(shortcut) {
        const settings = Object.assign({}, form.value("settings", {}))
        settings.url = shortcut.url
        settings.fps = shortcut.fps
        settings.transparent = shortcut.transparent
        form.set("settings", settings)
        form.set("name", shortcut.name)
    }

    readonly property var shortcuts: [
        { label: qsTr("Overlay do Hinário"), hint: qsTr("Meu Hinário · localhost"), url: "http://localhost:[PORTA]/overlay",
          name: qsTr("Overlay do Hinário"), fps: 30, transparent: true,
          icon: "M9 18V5l12-2v13M6 21a3 3 0 1 0 0-6 3 3 0 0 0 0 6zM18 19a3 3 0 1 0 0-6 3 3 0 0 0 0 6z" },
        { label: qsTr("Placar / contagem"), hint: qsTr("Contador antes do evento"), url: "http://localhost:[PORTA]/placar",
          name: qsTr("Contagem regressiva"), fps: 15, transparent: true,
          icon: "M12 8v5l3 2M12 21a8 8 0 1 0 0-16 8 8 0 0 0 0 16zM9 2h6" },
        { label: qsTr("Chat do YouTube"), hint: qsTr("Mensagens da transmissão"),
          url: "https://www.youtube.com/live_chat?v=[ID-DA-LIVE]", name: qsTr("Chat da live"), fps: 15, transparent: true,
          icon: "M4 5h16v11H9l-5 4z" },
        { label: qsTr("Outra página"), hint: qsTr("Digite o endereço abaixo"), url: "https://[SITE-DA-IGREJA]/telao",
          name: qsTr("Página da igreja"), fps: 30, transparent: false, custom: true,
          icon: "M12 3a9 9 0 1 0 0 18 9 9 0 0 0 0-18zM3 12h18M12 3a14 14 0 0 1 0 18M12 3a14 14 0 0 0 0 18" }
    ]

    GridLayout {
        Layout.fillWidth: true
        columns: 2
        columnSpacing: 8
        rowSpacing: 8

        Repeater {
            model: root.shortcuts

            delegate: TChoiceButton {
                id: shortcut

                required property var modelData

                Layout.fillWidth: true
                Layout.preferredWidth: 1
                implicitHeight: 58
                alignLeft: true
                leftPadding: 56
                text: modelData.label
                subtitle: modelData.hint
                chosen: root.isChosen(modelData)
                Accessible.name: qsTr("Atalho: %1").arg(modelData.label)
                onClicked: root.pick(modelData)

                Rectangle {
                    x: 12
                    anchors.verticalCenter: parent.verticalCenter
                    width: 34
                    height: 34
                    radius: 8
                    color: Theme.field

                    LineIcon {
                        anchors.centerIn: parent
                        size: 17
                        path: shortcut.modelData.icon
                        color: shortcut.chosen ? Theme.accentText : Theme.textSecondary
                    }
                }
            }
        }
    }
}
