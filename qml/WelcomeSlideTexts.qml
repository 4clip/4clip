import QtQuick

// Textos dos cinco slides das boas-vindas (design/mockup/Onboarding), na ordem. No QML para
// trocar de idioma ao vivo.
QtObject {
    readonly property var slides: [
        { kicker: qsTr("BEM-VINDO"),
          title: qsTr("Seu evento ao vivo, do jeito que a igreja precisa"),
          body: qsTr("O 4clip junta câmeras, vídeos, slides, letras e títulos numa tela só, e manda o resultado para o telão, a transmissão e a gravação ao mesmo tempo."),
          points: [qsTr("Feito para ser operado por voluntários"),
                   qsTr("Funciona sem internet; transmite quando houver"),
                   qsTr("Tudo guardado em presets prontos para o próximo evento")] },
        { kicker: qsTr("O JEITO DE TRABALHAR"),
          title: qsTr("Prepare no preview, mande ao ar no program"),
          body: qsTr("À esquerda fica o preview: o que vai entrar a seguir, que só você vê. À direita, o program: o que está no ar agora."),
          points: [qsTr("Clique num input para mandá-lo ao preview"),
                   qsTr("CUT troca na hora; Quick Play troca com a transição escolhida"),
                   qsTr("Duplo clique leva direto ao ar")] },
        { kicker: qsTr("AS PEÇAS"),
          title: qsTr("Inputs, overlays e transições"),
          body: qsTr("Cada fonte é um input: câmera, vídeo, imagem, slides, título, stream. Os overlays entram por cima do que está no ar, como o nome do pregador ou o logo."),
          points: [qsTr("Organize os inputs em abas: Câmeras, Louvor, Palavra, Avisos"),
                   qsTr("3 canais de overlay, ligados com um clique"),
                   qsTr("Fade, Merge, Wipe e Stinger com vídeo da igreja")] },
        { kicker: qsTr("TRANSMITIR E GRAVAR"),
          title: qsTr("Transmita e grave ao mesmo tempo"),
          body: qsTr("Mande para o YouTube, o Facebook e outro destino de uma vez, enquanto grava no computador. Se a internet cair, a gravação continua."),
          points: [qsTr("MultiCorder grava cada câmera em arquivo próprio"),
                   qsTr("Replay guarda os últimos segundos, como num batismo"),
                   qsTr("Envio da gravação para a nuvem depois do evento")] },
        { kicker: qsTr("CONTROLE"),
          title: qsTr("Controle de onde estiver"),
          body: qsTr("Pelo celular com o app 4clip Remoto, por um Stream Deck, por pads MIDI ou pelos atalhos do teclado."),
          points: [qsTr("O celular acha o 4clip sozinho na rede da igreja"),
                   qsTr("Cada aparelho recebe só as permissões que precisa"),
                   qsTr("Aperte ? na tela principal para ver os atalhos")] }
    ]
}
