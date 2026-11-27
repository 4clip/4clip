pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import FourclipUi

// Painel de propriedades de um input Hinário (ao vivo): configuração de apresentação, hino
// atual, apresentar/parar, troca de hino pela fila e as telas do hino: ‹ › andam uma tela, como
// nos Slides (StanzaStepper), e o clique numa tela pula para ela.
ColumnLayout {
    id: root

    required property InputDraftState form
    required property int inputId
    required property var controller
    readonly property var hub: controller.hub
    readonly property var account: controller.account
    // Ler `revision` faz a vista ser recalculada a cada mudança da apresentação.
    readonly property var view: hub.revision >= 0 ? hub.inputView(inputId) : ({})
    readonly property var hymn: view.hymn || ({})

    spacing: 20

    function run(action) {
        App.plugins.run(action, root.inputId)
    }

    LoginCard {
        Layout.fillWidth: true
        visible: !root.account.signedIn
        account: root.account
    }

    FormSection {
        Layout.fillWidth: true
        title: qsTr("Configuração de apresentação")

        SettingChoice {
            Layout.fillWidth: true
            settings: root.account.settings
            current: root.view.settingId || 0
            onChosen: settingId => root.hub.setInputSetting(root.inputId, settingId)
        }

        // Arte feita sobre preto por cima da câmera: o preto vira transparência (sem chave).
        TSwitchRow {
            Layout.fillWidth: true
            title: qsTr("Fundo transparente")
            info: qsTr("Tira a cor de fundo e transforma o preto da imagem em transparência, mantendo o esmaecimento. Use para pôr a letra por cima da câmera.")
            checked: root.view.transparentBackground === true
            onToggled: checked => root.hub.setInputTransparent(root.inputId, checked)
        }

        // A configuração sumiu da conta: o input segue com a cópia do cache até o operador trocar.
        Text {
            Layout.fillWidth: true
            visible: root.view.settingRemoved === true
            text: qsTr("Configuração removida no Meu Hinário. Este input continua com a cópia guardada; escolha outra para trocar.")
            color: Theme.warningText
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
    }

    FormSection {
        Layout.fillWidth: true
        title: qsTr("Hino atual")

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    Layout.fillWidth: true
                    text: root.hymn.id ? qsTr("%1 · %2").arg(root.hymn.number).arg(root.hymn.name)
                                       : qsTr("Nenhum hino escolhido")
                    color: Theme.text
                    font.family: Theme.sans
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }
                Text {
                    text: root.hymn.hymnalName || qsTr("Abra a janela Hinário para buscar")
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 12
                }
            }
            TButton {
                implicitHeight: 36
                text: qsTr("Abrir Hinário")
                onClicked: root.controller.hub.windowOpen = true
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            TButton {
                implicitHeight: 36
                text: qsTr("‹ Hino anterior")
                onClicked: root.run("meuhinario.previousHymn")
            }
            TButton {
                implicitHeight: 36
                text: qsTr("Próximo hino ›")
                onClicked: root.run("meuhinario.nextHymn")
            }
            Item { Layout.fillWidth: true }
            TButton {
                implicitHeight: 36
                enabled: !!root.hymn.id
                text: root.view.visible ? qsTr("■ Parar") : qsTr("▶︎ Apresentar")
                ink: root.view.visible ? Theme.dangerText : Theme.success
                onClicked: root.run("meuhinario.toggle")
            }
        }
    }

    FormSection {
        Layout.fillWidth: true
        visible: !!root.hymn.id
        title: qsTr("Telas · clique para pular (%n linha(s) por tela)", "", root.view.linesPerSlide || 0)

        StanzaStepper {
            Layout.fillWidth: true
            inputId: root.inputId
            view: root.view
        }

        Repeater {
            model: root.view.slides || []

            TButton {
                required property var modelData
                required property int index
                Layout.fillWidth: true
                implicitHeight: 40
                alignLeft: true
                text: qsTr("%1  %2").arg(index + 1).arg(modelData.label)
                subtitle: modelData.preview
                ink: modelData.chorus ? Theme.warning : Theme.text
                fill: modelData.current ? Theme.selected : Theme.button
                stroke: modelData.current ? Theme.accent : Theme.fieldBorder
                onClicked: root.hub.jump(root.inputId, modelData.verse, modelData.offset)
            }
        }
    }
}
