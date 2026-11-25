#pragma once

#include <QtGlobal>

#include <functional>

namespace fourclip::placar {

// De onde o plugin tira as horas: o tempo monotônico do relógio do jogo (QElapsedTimer, não
// anda para trás se o operador mexer na hora do sistema) e a hora do sistema (época em ms), só
// para gravar `savedAt` e o `at` do estado da API. Os testes passam funções com números fixos.
struct ClockSource
{
    std::function<qint64()> monotonicMs;
    std::function<qint64()> wallMs;

    static ClockSource system();
};

} // namespace fourclip::placar
