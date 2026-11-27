#pragma once

#include "OutputSettings.h"

namespace fourclip {

// O botão Tela cheia do rodapé, como o Fullscreen do vMix: age na primeira saída que leva o
// program a um monitor ou janela. Nunca liga NDI, SDI ou câmera virtual. Sem nenhuma saída
// assim, ligar ajusta uma saída desligada (de monitor ou janela, se houver) para program no
// segundo monitor automático; com as quatro em uso por outras coisas, não faz nada.
class ProgramScreenOutput
{
public:
    // Índice da saída do botão; -1 se nenhuma leva o program a um monitor ou janela.
    static int find(const ExternalOutputs &outputs);
    static bool isOn(const ExternalOutputs &outputs);
    // As saídas depois de apertar o botão (iguais às de entrada se não há o que fazer).
    static ExternalOutputs switched(const ExternalOutputs &outputs, bool on);
    // Escolher a tela pelo menu do botão: a saída do botão passa a ir para `destination` e
    // liga. Só monitor, automático ou janela; outro destino não muda nada.
    static ExternalOutputs aimedAt(const ExternalOutputs &outputs, const OutputDestination &destination);

private:
    static int firstFree(const ExternalOutputs &outputs);
};

} // namespace fourclip
