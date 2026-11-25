import QtQuick
import QtQuick.Layouts

// Configurações › Vídeo e saída › Processamento (mockup SettingsGeneral): a placa de vídeo que o
// motor usa, o filtro de redimensionamento e a decodificação por hardware. Ficam no preset e,
// como o formato, ficam travados enquanto algo está no ar (a decodificação refaz os vídeos).
SettingsCard {
    id: card

    readonly property var video: App.videoSettings
    readonly property var processing: video.processing
    readonly property var qualities: [
        { id: "bicubic", name: qsTr("Bicúbico (recomendado)") },
        { id: "bilinear", name: qsTr("Bilinear (mais leve)") },
        { id: "lanczos", name: qsTr("Lanczos (mais nítido, mais pesado)") }
    ]

    title: qsTr("Processamento")
    description: qsTr("A placa de vídeo faz a mixagem, as transições e a codificação.")
    enabled: !video.locked
    opacity: enabled ? 1 : 0.45

    RowLayout {
        Layout.fillWidth: true
        spacing: 12

        // TODO(etapa 4): escolher a GPU. O Mac tem uma só; a lista só serve em PCs com duas.
        FormField {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignTop
            enabled: false
            opacity: card.enabled ? 0.45 : 1 // o cartão travado já apaga tudo
            label: qsTr("GPU usada")
            status: qsTr("Mudar a GPU reinicia o motor de vídeo (2–3 s sem imagem).")

            TComboBox {
                Layout.fillWidth: true
                model: [{ id: "auto", name: card.video.gpuName.length > 0
                                             ? qsTr("Automático · %1").arg(card.video.gpuName)
                                             : qsTr("Automático") }]
                textRole: "name"
                valueRole: "id"
                currentIndex: 0
                Accessible.name: qsTr("GPU usada")
            }
        }

        FormField {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignTop
            label: qsTr("Qualidade de redimensionamento")
            status: qsTr("Usado quando a câmera tem resolução diferente do projeto.")

            TComboBox {
                Layout.fillWidth: true
                model: card.qualities
                textRole: "name"
                valueRole: "id"
                currentIndex: shownIndex()
                Accessible.name: qsTr("Qualidade de redimensionamento")
                onActivated: {
                    card.video.setScaleQuality(currentValue)
                    // Mostra o que o motor confirmou (a troca pode ser recusada).
                    currentIndex = Qt.binding(shownIndex)
                }

                // Depende de count: a lista chega depois do primeiro cálculo.
                function shownIndex(): int {
                    return count > 0 ? indexOfValue(card.processing.scaleQuality) : -1
                }
            }
        }
    }

    GridLayout {
        Layout.fillWidth: true
        columns: 2
        columnSpacing: 12
        rowSpacing: 8

        TSwitchRow {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            title: qsTr("Decodificação por hardware")
            status: qsTr("Vídeos e listas usam a GPU para abrir, aliviando o processador. Trocar recomeça os vídeos.")
            checked: card.processing.hardwareDecoding
            onToggled: on => card.video.setHardwareDecoding(on)
        }
        // Sempre ligado, sem escolha: no Mac a libobs só tem o "buffering" do plugin de câmera, e o
        // 4clip já abre toda câmera sem ele (ObsSourceFactory::camera). Não há outro quadro a ganhar
        // na libobs; quando houver (placas de captura com buffer próprio), vira escolha aqui.
        TSwitchRow {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            title: qsTr("Modo de baixa latência")
            status: qsTr("Sempre ligado: as câmeras já vão para a tela sem buffer, com o menor atraso possível.")
            checked: true
            enabled: false
            opacity: card.enabled ? 0.45 : 1
        }
    }
}
