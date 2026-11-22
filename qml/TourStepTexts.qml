import QtQuick

// Textos dos nove passos do tour (design/mockup/OnboardingTour), na ordem de TourSteps.
// Ficam no QML para trocar de idioma ao vivo; o que cada passo espera fica no C++.
// action vazio: passo de informação ("Entendi") ou o fim.
QtObject {
    readonly property var steps: [
        { title: qsTr("Vamos montar seu primeiro evento"),
          body: qsTr("Em 5 minutos você vai pôr uma câmera no ar, colocar um nome por cima e saber onde ligar a transmissão. Pode sair quando quiser."),
          action: "" },
        { title: qsTr("Adicione a primeira câmera"),
          body: qsTr("Todo conteúdo do Take é um input. Comece pela câmera: escolha qual é e veja a imagem antes de adicionar."),
          action: qsTr("Clique em “+ Input” e escolha Câmera") },
        { title: qsTr("Agora um título"),
          body: qsTr("Títulos e lower thirds mostram o nome de quem fala. Adicione um com o nome do pregador; ele entra na grade como a câmera."),
          action: qsTr("Adicione um “Título e lower third”") },
        { title: qsTr("Mande a câmera ao preview"),
          body: qsTr("Clique no cartão da câmera. Ela aparece no preview, à esquerda, com a borda verde. Só você vê o preview."),
          action: qsTr("Clique no cartão da câmera que você adicionou") },
        { title: qsTr("Ponha no ar"),
          body: qsTr("CUT troca na hora. Quick Play troca com a transição marcada (Fade). O que está no preview vai para o program."),
          action: qsTr("Aperte Quick Play ou CUT") },
        { title: qsTr("Isto é o program"),
          body: qsTr("O program, com a borda vermelha, é o que vai para o telão, a transmissão e a gravação. Repare na etiqueta PROGRAM no cartão da câmera."),
          action: "" },
        { title: qsTr("Nome por cima, sem trocar a câmera"),
          body: qsTr("Os overlays entram por cima do que está no ar. Clique no botão 1 do cartão do título para pô-lo no Overlay 1; o mesmo botão tira."),
          action: qsTr("No cartão do título, clique no botão 1") },
        { title: qsTr("Gravar e transmitir"),
          body: qsTr("Quando o evento começar, Gravar e Transmitir ficam aqui. Os destinos (YouTube, Facebook) se configuram uma vez em Configurações › Transmissão."),
          action: "" },
        { title: qsTr("Pronto para o seu primeiro evento"),
          body: qsTr("Você já sabe o caminho: input no preview, Quick Play ou CUT, overlay por cima. Agora crie o preset do seu evento ou veja mais:"),
          action: "" }
    ]

    // Links do último passo: página de Configurações que cada um abre.
    readonly property var links: [
        { page: "atalhos", name: qsTr("Ver os atalhos do teclado") },
        { page: "transmissao", name: qsTr("Configurar a transmissão") },
        { page: "api", name: qsTr("Conectar o celular (Take Remoto)") }
    ]

    function step(index) {
        return steps[Math.max(0, Math.min(index, steps.length - 1))]
    }
}
