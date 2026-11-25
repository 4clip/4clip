import QtQuick

// Textos dos nove passos do tour (design/mockup/OnboardingTour), na ordem de TourSteps.
// Ficam no QML para trocar de idioma ao vivo; o que cada passo espera fica no C++.
// action vazio: passo de informação ("Entendi") ou o fim. addInputHint: a faixa do tour dentro do
// diálogo "Adicionar input", pelo controle que o TourDialogGuide (C++) destaca. Sem câmera
// ligada, os passos que falam dela usam os textos de withoutCamera.
QtObject {
    readonly property var steps: [
        { title: qsTr("Vamos montar seu primeiro evento"),
          body: qsTr("Em 5 minutos você vai pôr uma câmera no ar, colocar um nome por cima e saber onde ligar a transmissão. Pode sair quando quiser."),
          action: "" },
        { title: qsTr("Adicione a primeira câmera"),
          body: qsTr("Todo conteúdo do 4clip é um input. Comece pela câmera: escolha qual é e veja a imagem antes de adicionar."),
          action: qsTr("Clique em “+ Input” e escolha Câmera") },
        { title: qsTr("Agora um título"),
          body: qsTr("Títulos e lower thirds mostram o nome de quem fala. No cartão “Adicionar input”, o último da grade, o 4clip já abre no tipo Título: escreva o nome do pregador e adicione. Ele entra na grade como a câmera."),
          action: qsTr("Clique no cartão “Adicionar input” da grade e adicione o título") },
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
        { page: "api", name: qsTr("Conectar o celular (4clip Remoto)") }
    ]

    // Sem câmera ligada (App.tour.cameraMissing), a captura de tela faz o papel dela: estes campos
    // trocam os dos passos que falam da câmera (pelo índice do passo).
    readonly property var withoutCamera: ({
        1: { title: qsTr("Adicione a captura de tela"),
             body: qsTr("Todo conteúdo do 4clip é um input. Nenhuma câmera ligada: no tour, a captura de tela faz o papel dela. Escolha a tela e veja a imagem antes de adicionar."),
             action: qsTr("Clique em “+ Input” e escolha Captura de tela") },
        3: { title: qsTr("Mande a captura de tela ao preview"),
             body: qsTr("Clique no cartão da captura de tela. Ela aparece no preview, à esquerda, com a borda verde. Só você vê o preview."),
             action: qsTr("Clique no cartão da captura de tela que você adicionou") },
        5: { body: qsTr("O program, com a borda vermelha, é o que vai para o telão, a transmissão e a gravação. Repare na etiqueta PROGRAM no cartão da captura de tela.") },
        6: { title: qsTr("Nome por cima, sem trocar a imagem") }
    })

    // Texto da faixa do diálogo para a dica `hint` (TourDialogGuide.Hint) do tipo `kind`;
    // `kindName` é o nome do tipo na lista. Vazio: sem dica.
    function addInputHint(hint, kind, kindName) {
        switch (hint) {
        case TourDialogGuide.ChooseKind:
            return kind === InputKind.Screen
                ? qsTr("Nenhuma câmera encontrada. Para seguir o tour, escolha “%1” na lista à esquerda.").arg(kindName)
                : qsTr("Escolha “%1” na lista à esquerda.").arg(kindName)
        case TourDialogGuide.FillSource:
            return sourceHint(kind)
        case TourDialogGuide.NameInput:
            return qsTr("Dê um nome fácil de reconhecer, como “%1”.").arg(nameExample(kind))
        case TourDialogGuide.Confirm:
            return kind === InputKind.Title
                ? qsTr("Clique em “Adicionar input”, embaixo à direita. No tour, o título entra na grade sem ir para o preview.")
                : qsTr("Confira a imagem na prévia e clique em “Adicionar input”, embaixo à direita.")
        }
        return ""
    }

    function sourceHint(kind) {
        if (kind === InputKind.Title)
            return qsTr("Escreva o nome do pregador no campo Título, por exemplo “Pr. João Silva”.")
        if (kind === InputKind.Screen)
            return qsTr("Escolha qual tela capturar. A imagem aparece na prévia à direita.")
        return qsTr("Escolha qual câmera usar. A imagem aparece na prévia à direita.")
    }

    function nameExample(kind) {
        if (kind === InputKind.Title)
            return qsTr("Pregador")
        if (kind === InputKind.Screen)
            return qsTr("Tela dos slides")
        return qsTr("Câmera Púlpito")
    }

    function step(index) {
        const at = Math.max(0, Math.min(index, steps.length - 1))
        const swap = App.tour.cameraMissing ? withoutCamera[at] : undefined
        return swap ? Object.assign({}, steps[at], swap) : steps[at]
    }
}
