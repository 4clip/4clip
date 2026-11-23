pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Aba do painel de propriedades. Posição: enquadramento (vídeo), zoom, pan, rotação e recorte.
// Edita o rascunho `form` (InputDraftState); o painel aplica ao vivo.
ColumnLayout {
    id: root

    property InputDraftState form

    // Os três atalhos do mockup, dentre as posições prontas do domínio (PlacementPresets).
    readonly property var shortcutKeys: ["fullscreen", "pipTopRight", "halfLeft"]
    readonly property var presets: App.inputLibrary.placementPresets.filter(
                                       preset => shortcutKeys.indexOf(preset.key) >= 0)

    readonly property real zoom: form ? form.part("placement", "zoom", 1) : 1
    readonly property real panX: form ? form.part("placement", "panX", 0) : 0
    readonly property real panY: form ? form.part("placement", "panY", 0) : 0
    readonly property real rotationDeg: form ? form.part("placement", "rotation", 0) : 0
    readonly property var crop: form ? form.part("placement", "crop", {}) : ({})

    function signed(value, digits) {
        return (value > 0 ? "+" : "") + Number(value).toLocaleString(Qt.locale(), "f", digits)
    }

    // O preset troca zoom, pan e rotação; o recorte da fonte continua.
    function applyPreset(preset) {
        const placement = Object.assign({}, form.value("placement", {}))
        for (const field of ["zoom", "panX", "panY", "rotation"])
            placement[field] = preset.placement[field]
        form.set("placement", placement)
    }

    function setCrop(side, pixels) {
        const copy = Object.assign({}, crop)
        copy[side] = pixels
        form.setPart("placement", "crop", copy)
    }

    spacing: 16

    component CropField: FormField {
        id: cropField

        property string side

        TTextField {
            Layout.fillWidth: true
            mono: true
            text: String(root.crop[cropField.side] || 0)
            validator: IntValidator { bottom: 0; top: 16384 }
            Accessible.name: cropField.label
            onEditingFinished: root.setCrop(cropField.side, parseInt(text) || 0)
        }
    }

    FrameFitChoice {
        visible: root.form ? App.inputLibrary.frameFitSupported(root.form.kind) : false
        Layout.fillWidth: true
        form: root.form
    }

    // Miniatura do quadro: o retângulo mostra onde o input fica (só desenho).
    Rectangle {
        id: frame
        Layout.fillWidth: true
        Layout.preferredHeight: width * 9 / 16
        radius: 8
        color: Theme.field
        border.color: Theme.cardBorder
        clip: true


        Rectangle {
            width: frame.width * root.zoom
            height: frame.height * root.zoom
            x: frame.width / 2 * (1 + root.panX) - width / 2
            y: frame.height / 2 * (1 - root.panY) - height / 2
            rotation: root.rotationDeg
            color: Theme.frame
            border.color: Theme.accent
            border.width: 2

            Text {
                anchors.fill: parent
                anchors.margins: 4
                text: root.form ? root.form.value("name", "") : ""
                color: Theme.textTertiary
                font.family: Theme.sans
                font.pixelSize: 11
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
            }
        }

        // Linhas de centro por cima, como no mockup.
        Rectangle { x: frame.width / 2; width: 1; height: frame.height; color: Theme.panelBorder }
        Rectangle { y: frame.height / 2; width: frame.width; height: 1; color: Theme.panelBorder }
    }

    TSliderRow {
        Layout.fillWidth: true
        label: qsTr("Zoom")
        info: qsTr("1× mostra o enquadramento escolhido; acima de 1× aproxima, abaixo de 1× afasta.")
        from: 0.1; to: 3; stepSize: 0.01
        value: root.zoom
        display: qsTr("%1×").arg(Number(root.zoom).toLocaleString(Qt.locale(), "f", 2))
        onMoved: value => root.form.setPart("placement", "zoom", value)
    }

    TSliderRow {
        Layout.fillWidth: true
        label: qsTr("Pan X")
        info: qsTr("Desloca o centro na horizontal: 1 leva o centro à borda direita, -1 à esquerda.")
        from: -2; to: 2; stepSize: 0.01
        value: root.panX
        display: root.signed(root.panX, 2)
        onMoved: value => root.form.setPart("placement", "panX", value)
    }

    TSliderRow {
        Layout.fillWidth: true
        label: qsTr("Pan Y")
        info: qsTr("Desloca o centro na vertical: 1 leva o centro à borda de cima, -1 à de baixo.")
        from: -2; to: 2; stepSize: 0.01
        value: root.panY
        display: root.signed(root.panY, 2)
        onMoved: value => root.form.setPart("placement", "panY", value)
    }

    TSliderRow {
        Layout.fillWidth: true
        label: qsTr("Rotação")
        info: qsTr("Graus no sentido horário, em torno do centro do input.")
        from: -180; to: 180; stepSize: 1
        value: root.rotationDeg
        display: qsTr("%1°").arg(root.signed(root.rotationDeg, 0))
        onMoved: value => root.form.setPart("placement", "rotation", value)

        TButton {
            implicitHeight: 28
            leftPadding: 10
            rightPadding: 10
            textSize: 11
            text: qsTr("Restaurar")
            enabled: root.rotationDeg !== 0
            onClicked: root.form.setPart("placement", "rotation", 0)
        }
    }

    FormSection {
        Layout.fillWidth: true
        title: qsTr("Recorte (px)")
        info: qsTr("Pixels cortados de cada borda da imagem original, antes do zoom.")

        GridLayout {
            Layout.fillWidth: true
            columns: 4
            columnSpacing: 8

            CropField { Layout.fillWidth: true; Layout.preferredWidth: 1; label: qsTr("Esquerda"); side: "left" }
            CropField { Layout.fillWidth: true; Layout.preferredWidth: 1; label: qsTr("Topo"); side: "top" }
            CropField { Layout.fillWidth: true; Layout.preferredWidth: 1; label: qsTr("Direita"); side: "right" }
            CropField { Layout.fillWidth: true; Layout.preferredWidth: 1; label: qsTr("Base"); side: "bottom" }
        }
    }

    Flow {
        Layout.fillWidth: true
        spacing: 6

        Repeater {
            model: root.presets

            TButton {
                required property var modelData
                implicitHeight: 36
                leftPadding: 11
                rightPadding: 11
                textSize: 12
                text: modelData.name
                onClicked: root.applyPreset(modelData)
            }
        }
    }
}
