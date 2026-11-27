pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

// Aba do painel de propriedades. Imagem: correção de cor, chroma key e luma key (LumaKeyCard).
// Edita o rascunho `form` (InputDraftState); o painel aplica ao vivo.
// Chaves em `image` (ImageAdjust::toMap): brightness, contrast, saturation, hue, gamma e o
// submapas chroma {enabled, color, tolerance, smoothness} e luma {enabled, threshold, smoothness}.
ColumnLayout {
    id: root

    property InputDraftState form

    // Valores neutros do ImageAdjust: fallback quando a chave falta e alvo do "Restaurar".
    readonly property var neutralColor: ({ brightness: 0, contrast: 1, saturation: 1, hue: 0, gamma: 1 })
    readonly property var defaultChroma: ({ enabled: false, color: Theme.chromaKeyDefault, tolerance: 32, smoothness: 8 })
    readonly property var chroma: form ? form.part("image", "chroma", {}) : ({})
    readonly property bool chromaOn: chromaValue("enabled")

    spacing: 18

    function colorValue(field) {
        return form ? form.part("image", field, neutralColor[field]) : neutralColor[field]
    }

    function setColorValue(field, value) {
        form.setPart("image", field, value)
    }

    function resetColor() {
        form.set("image", Object.assign({}, form.value("image", {}), neutralColor))
    }

    function chromaValue(field) {
        return chroma[field] !== undefined ? chroma[field] : defaultChroma[field]
    }

    function setChromaValue(field, value) {
        const copy = Object.assign({}, chroma)
        copy[field] = value
        form.setPart("image", "chroma", copy)
    }

    // "+0,25" / "-0,25": sinal explícito, como no mockup.
    function signed(value, decimals) {
        const text = Number(value).toLocaleString(Qt.locale(), "f", decimals)
        return value > 0 ? "+" + text : text
    }

    function plain(value, decimals) {
        return Number(value).toLocaleString(Qt.locale(), "f", decimals)
    }

    ChromaKeyPicker { id: eyedropper }

    // A cor escolhida no conta-gotas entra no rascunho, como se fosse digitada.
    Connections {
        target: App.colorPicker
        function onPicked(inputId, color) {
            if (root.form && inputId === root.form.inputId)
                root.setChromaValue("color", color)
        }
    }


    // Correção de cor
    ColumnLayout {
        Layout.fillWidth: true
        spacing: 12

        RowLayout {
            Layout.fillWidth: true

            Text {
                Layout.fillWidth: true
                text: qsTr("Correção de cor").toUpperCase()
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 11
                font.weight: Font.Bold
                font.letterSpacing: 1.2
            }
            TButton {
                implicitHeight: 28
                leftPadding: 10
                rightPadding: 10
                textSize: 11
                ink: Theme.textButton
                text: qsTr("Restaurar")
                onClicked: root.resetColor()
            }
        }

        TSliderRow {
            label: qsTr("Brilho")
            from: -1; to: 1; stepSize: 0.01
            value: root.colorValue("brightness")
            display: root.signed(value, 2)
            onMoved: value => root.setColorValue("brightness", value)
        }
        TSliderRow {
            label: qsTr("Contraste")
            from: 0; to: 2; stepSize: 0.01
            value: root.colorValue("contrast")
            display: root.plain(value, 2)
            onMoved: value => root.setColorValue("contrast", value)
        }
        TSliderRow {
            label: qsTr("Saturação")
            from: 0; to: 2; stepSize: 0.01
            value: root.colorValue("saturation")
            display: root.plain(value, 2)
            onMoved: value => root.setColorValue("saturation", value)
        }
        TSliderRow {
            label: qsTr("Matiz")
            from: -180; to: 180; stepSize: 1
            value: root.colorValue("hue")
            display: qsTr("%1°").arg(root.signed(value, 0))
            onMoved: value => root.setColorValue("hue", value)
        }
        TSliderRow {
            label: qsTr("Gama")
            from: 0.2; to: 3; stepSize: 0.01
            value: root.colorValue("gamma")
            display: root.plain(value, 2)
            onMoved: value => root.setColorValue("gamma", value)
        }
    }

    // Chroma key: o interruptor é o cabeçalho do cartão; os ajustes só aparecem ligado.
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: chromaColumn.implicitHeight
        radius: Theme.radiusCard
        color: Theme.card
        border.color: Theme.cardBorder

        ColumnLayout {
            id: chromaColumn
            width: parent.width
            spacing: 0

            TSwitchRow {
                Layout.fillWidth: true
                color: "transparent"
                border.width: 0
                title: qsTr("Chroma key")
                info: qsTr("Remove o fundo verde ou azul.")
                checked: root.chromaOn
                onToggled: checked => root.setChromaValue("enabled", checked)
            }

            ColumnLayout {
                visible: root.chromaOn
                Layout.fillWidth: true
                Layout.leftMargin: 12
                Layout.rightMargin: 12
                Layout.bottomMargin: 12
                spacing: 12

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Cor da chave")
                        color: Theme.textButton
                        font.family: Theme.sans
                        font.pixelSize: 12
                    }
                    Rectangle {
                        implicitWidth: 28
                        implicitHeight: 28
                        radius: 6
                        color: root.chromaValue("color")
                        border.color: Theme.fieldBorder
                    }
                    TTextField {
                        id: hexField
                        implicitWidth: 92
                        implicitHeight: 28
                        mono: true
                        font.pixelSize: 12
                        validator: RegularExpressionValidator { regularExpression: /#?[0-9A-Fa-f]{0,6}/ }
                        Accessible.name: qsTr("Cor da chave em hexadecimal")
                        onEditingFinished: {
                            const hex = text.replace("#", "")
                            if (hex.length === 6)
                                root.setChromaValue("color", "#" + hex.toUpperCase())
                            text = root.chromaValue("color").toUpperCase()
                        }

                        Binding on text {
                            when: !hexField.activeFocus
                            value: root.chromaValue("color").toUpperCase()
                        }
                    }
                    // Lê a cor num quadro cru do input (sem estes filtros): ChromaKeyPicker.
                    TButton {
                        enabled: App.colorPicker.available && root.form !== null && root.form.inputId >= 0
                        implicitHeight: 28
                        leftPadding: 10
                        rightPadding: 10
                        textSize: 11
                        ink: Theme.textButton
                        text: qsTr("Conta-gotas")
                        Accessible.name: qsTr("Escolher a cor da chave no quadro do input")
                        onClicked: eyedropper.openFor(root.form.inputId)
                    }
                }

                TSliderRow {
                    label: qsTr("Tolerância")
                    from: 0; to: 100; stepSize: 1
                    value: root.chromaValue("tolerance")
                    display: qsTr("%1%").arg(Math.round(value))
                    onMoved: value => root.setChromaValue("tolerance", Math.round(value))
                }
                TSliderRow {
                    label: qsTr("Suavização da borda")
                    from: 0; to: 50; stepSize: 1
                    value: root.chromaValue("smoothness")
                    display: qsTr("%1%").arg(Math.round(value))
                    onMoved: value => root.setChromaValue("smoothness", Math.round(value))
                }
            }
        }
    }

    LumaKeyCard {
        form: root.form
    }
}
