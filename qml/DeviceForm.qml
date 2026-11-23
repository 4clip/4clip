import QtQuick
import QtQuick.Layouts

// Formulário de inputs que usam um dispositivo do sistema: câmera ou captura de tela.
FormSection {
    id: root

    property InputDraftState form
    property int kind: InputKind.Camera
    readonly property bool isCamera: kind === InputKind.Camera
    readonly property string settingKey: isCamera ? "device" : "display"
    readonly property var devices: App.inputLibrary.devices(kind)

    title: isCamera ? qsTr("Dispositivo") : qsTr("O que capturar")
    sourceField: picker

    function choose(index) {
        if (index < 0 || index >= devices.length)
            return
        form.setSetting(settingKey, devices[index].id)
        form.set("sourceLabel", devices[index].name)
        if (isCamera)
            keepResolutionFor(devices[index].id)
    }

    // Câmera nova que não aceita a resolução escolhida: o rascunho volta à automática, a que o
    // motor usaria, para o preset não guardar uma resolução que a tela não mostra.
    function keepResolutionFor(device) {
        const saved = form.setting("resolution", "auto")
        const kept = App.inputLibrary.effectiveResolution(device, saved)
        if (kept !== saved)
            form.setSetting("resolution", kept)
    }

    // Já vem com o primeiro dispositivo escolhido: menos um clique no caso comum.
    function chooseFirstIfEmpty() {
        if (form.setting(settingKey, "") === "" && devices.length > 0)
            choose(0)
    }

    // Adiado: o formulário nasce durante a troca de tipo, e mudar o rascunho ali cria um ciclo.
    // Timer filho (e não Qt.callLater): se o operador trocar de tipo antes, ele morre junto.
    Timer {
        id: autoPick
        interval: 0
        onTriggered: root.chooseFirstIfEmpty()
    }
    Component.onCompleted: autoPick.start()
    // Câmera e tela usam o mesmo formulário: ao trocar o tipo, a lista muda depois do kind.
    onKindChanged: autoPick.restart()

    FormField {
        Layout.fillWidth: true
        label: root.isCamera ? qsTr("Câmera") : qsTr("Tela")
        info: root.isCamera ? qsTr("Webcams, placas de captura e a câmera do iPhone (Continuidade).")
                            : qsTr("A tela inteira vira um input, como um projetor ligado ao computador.")
        statusIsWarning: true
        status: root.devices.length > 0 ? ""
              : root.isCamera ? qsTr("Nenhuma câmera encontrada. Confira o cabo e se ela está ligada.")
                              : qsTr("Nenhuma tela encontrada.")

        TComboBox {
            id: picker
            Layout.fillWidth: true
            model: root.devices
            enabled: root.devices.length > 0
            currentIndex: count > 0 ? indexOfValue(root.form.setting(root.settingKey, "")) : -1
            Accessible.name: root.isCamera ? qsTr("Câmera") : qsTr("Tela")
            onActivated: index => root.choose(index)
        }
    }

    CameraFormatFields {
        visible: root.isCamera
        Layout.fillWidth: true
        form: root.form
    }

    TSwitchRow {
        visible: !root.isCamera
        Layout.fillWidth: true
        title: qsTr("Mostrar o cursor do mouse")
        info: qsTr("Deixe desligado para slides e letras.")
        checked: root.form.setting("showCursor", false)
        onToggled: on => root.form.setSetting("showCursor", on)
    }
}
