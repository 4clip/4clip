#pragma once

#include <QList>
#include <QtGlobal>

#include <functional>

namespace fourclip {

// Quando reiniciar um plugin que caiu: até MaxRestarts reinícios dentro de WindowMs. A queda
// seguinte dentro da janela desiste, até o operador reativar o plugin (reset).
class RestartPolicy
{
public:
    // Milissegundos de um relógio monotônico; injetado para os testes.
    using Clock = std::function<qint64()>;

    static constexpr int MaxRestarts = 3;
    static constexpr qint64 WindowMs = 60'000;

    explicit RestartPolicy(Clock clock = steadyClock());

    // Registra uma queda. true: pode reiniciar; false: desistiu.
    bool crashed();
    // Reinícios dentro da janela atual.
    int recentRestarts() const;
    void reset();

    static Clock steadyClock();

private:
    void forgetOldCrashes(qint64 now);

    Clock m_clock;
    QList<qint64> m_crashes;
};

} // namespace fourclip
