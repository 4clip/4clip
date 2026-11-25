#pragma once

#include "ApiFunctions.h"

#include <QCoreApplication>

#include <functional>
#include <optional>

namespace fourclip {

class TransitionsController;

// Funções da API para os 4 botões de transição, com os nomes do vMix:
//   Transition1..4             leva o preview ao ar com o n-ésimo botão (input opcional);
//   Stinger1..4                idem com o n-ésimo botão do tipo Stinger;
//   SetTransitionEffect1..4    troca o tipo do botão (value = Cut, Fade, Merge, Wipe, Stinger);
//   SetTransitionDuration1..4  troca a duração do botão (value em ms, ajustada aos limites).
// Todas exigem a permissão Inputs (quem a registra decide). Rodar a transição vai pelo
// `RunNamed` do ApiFunctions (as mesmas regras do `Transition` por nome); a configuração vai
// pelo TransitionsController, que valida e marca o preset como modificado.
class ApiTransitionFunctions
{
    Q_DECLARE_TR_FUNCTIONS(ApiTransitionFunctions)

public:
    using Function = std::function<ApiResult(const ApiParams &)>;
    using Register = std::function<void(const QString &name, Function function)>;
    // Leva o preview ao ar com o botão de nome `name` (com o input dos parâmetros, se veio).
    using RunNamed = std::function<ApiResult(const ApiParams &params, const QString &name)>;

    ApiTransitionFunctions(TransitionsController *transitions, RunNamed run);

    void addTo(const Register &add);

private:
    ApiResult runButton(int index, const ApiParams &params) const;
    ApiResult runStinger(int ordinal, const ApiParams &params) const;
    ApiResult setEffect(int index, const ApiParams &params) const;
    ApiResult setDuration(int index, const ApiParams &params) const;

    TransitionsController *m_transitions = nullptr;
    RunNamed m_run;
};

} // namespace fourclip
