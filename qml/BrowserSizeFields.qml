import QtQuick
import QtQuick.Layouts

// "Tamanho e quadros" do input Navegador: tamanho da página, quadros por segundo e zoom. As
// escolhas são as do mockup (AddBrowser.dc.html); os limites valem no C++ (BrowserSource).
FormSection {
    id: root

    property InputDraftState form
    readonly property int pageWidth: form.setting("width", 1920)
    readonly property int pageHeight: form.setting("height", 1080)
    readonly property string pageSize: "%1x%2".arg(pageWidth).arg(pageHeight)
    readonly property var sizeChoices: [
        { id: "1920x1080", name: qsTr("1920×1080 (Full HD)") },
        { id: "1280x720", name: qsTr("1280×720 (HD)") },
        { id: "1080x1920", name: qsTr("1080×1920 (vertical)") },
        { id: "3840x2160", name: qsTr("3840×2160 (4K)") }
    ]
    // Tamanho fora da lista (preset de outra versão, editado à mão, página de plugin) aparece
    // como mais uma escolha, em vez de deixar a lista em branco.
    readonly property var sizeModel: sizeChoices.some(choice => choice.id === pageSize)
        ? sizeChoices
        : sizeChoices.concat([{ id: pageSize, name: qsTr("%1×%2 (personalizado)").arg(pageWidth).arg(pageHeight) }])

    title: qsTr("Tamanho e quadros")
    info: qsTr("Para overlays, deixe igual à resolução do projeto (1920×1080). 15 fps basta para chat e placar e economiza CPU.")

    function setSize(value) {
        const parts = value.split("x")
        const settings = Object.assign({}, form.value("settings", {}))
        settings.width = Number(parts[0])
        settings.height = Number(parts[1])
        form.set("settings", settings)
    }

    GridLayout {
        Layout.fillWidth: true
        // Três lado a lado no "Adicionar input"; um embaixo do outro no painel de propriedades.
        columns: root.width >= 520 ? 3 : 1
        columnSpacing: 10
        rowSpacing: 10

        FormField {
            Layout.fillWidth: true
            Layout.preferredWidth: 14
            label: qsTr("Tamanho da página")
            TComboBox {
                Layout.fillWidth: true
                textRole: "name"
                valueRole: "id"
                model: root.sizeModel
                currentIndex: count > 0 ? indexOfValue(root.pageSize) : -1
                onActivated: root.setSize(currentValue)
            }
        }
        FormField {
            Layout.fillWidth: true
            Layout.preferredWidth: 10
            label: qsTr("Quadros por segundo")
            TComboBox {
                Layout.fillWidth: true
                textRole: "name"
                valueRole: "id"
                model: [
                    { id: 30, name: qsTr("30 fps") },
                    { id: 60, name: qsTr("60 fps") },
                    { id: 15, name: qsTr("15 fps (leve)") }
                ]
                currentIndex: count > 0 ? indexOfValue(root.form.setting("fps", 30)) : -1
                onActivated: root.form.setSetting("fps", currentValue)
            }
        }
        FormField {
            Layout.fillWidth: true
            Layout.preferredWidth: 10
            label: qsTr("Zoom da página")
            TComboBox {
                Layout.fillWidth: true
                textRole: "name"
                valueRole: "id"
                model: [100, 125, 150, 200].map(percent => ({ id: percent, name: qsTr("%1%").arg(percent) }))
                currentIndex: count > 0 ? indexOfValue(root.form.setting("zoom", 100)) : -1
                onActivated: root.form.setSetting("zoom", currentValue)
            }
        }
    }
}
