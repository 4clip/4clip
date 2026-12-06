import QtQuick
import QtQuick.Layouts

// Formulário de inputs que usam um dispositivo do sistema: câmera ou captura de tela.
FormSection {
    id: root

    property InputDraftState form
    property int kind: InputKind.Camera
    readonly property bool isCamera: kind === InputKind.Camera
    readonly property string settingKey: isCamera ? "device" : "display"
    // Câmeras: a lista guardada (CameraCatalog), lida em segundo plano e que muda sozinha quando
    // a leitura chega; abrir o formulário não enumera nada. Telas: lidas agora (é rápido).
    readonly property var devices: isCamera ? App.inputLibrary.cameras.devices : App.inputLibrary.devices(kind)
    // A primeira leitura das câmeras ainda não chegou: lista vazia ainda não quer dizer "nenhuma".
    readonly property bool searching: isCamera && !App.inputLibrary.cameras.scanned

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

    // Já vem com um dispositivo escolhido: menos um clique no caso comum. Câmera: a primeira que
    // nenhum input usa (InputsController::freeCamera), para duas placas iguais abrirem na livre.
    function chooseFirstIfEmpty() {
        if (form.setting(settingKey, "") !== "" || devices.length === 0)
            return
        const free = isCamera ? App.inputLibrary.freeCamera() : ""
        choose(Math.max(0, devices.findIndex(entry => entry.id === free)))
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
    // A leitura das câmeras chegou depois de o formulário abrir (ou uma placa foi ligada).
    onDevicesChanged: autoPick.restart()
    // O diálogo abriu de novo no mesmo tipo: o formulário continua, mas o rascunho é outro.
    Connections {
        target: root.form
        function onDraftChanged() { autoPick.restart() }
    }

    FormField {
        Layout.fillWidth: true
        label: root.isCamera ? qsTr("Câmera") : qsTr("Tela")
        info: root.isCamera ? qsTr("Webcams, placas de captura e a câmera do iPhone (Continuidade).")
                            : qsTr("A tela inteira vira um input, como um projetor ligado ao computador.")
        statusIsWarning: !root.searching
        status: root.devices.length > 0 ? ""
              : root.searching ? qsTr("Procurando câmeras…")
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
