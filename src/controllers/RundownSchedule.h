#pragma once

#include "Rundown.h"

#include <QObject>
#include <QTimer>

#include <functional>

namespace fourclip {

// Relógio das horas marcadas: a cada segundo vê se o relógio passou pela hora marcada de algum
// bloco (`due`), pela hora de fim de algum bloco (`endDue`) ou pela hora de algum item (`itemDue`). Só a passagem conta: abrir o preset depois da hora não
// dispara, e um salto grande do relógio (computador acordando, hora do sistema trocada) só
// acerta a referência, sem disparar o que ficou para trás.
class RundownSchedule : public QObject
{
    Q_OBJECT

public:
    // Agora em ms desde a meia-noite (hora local).
    using Now = std::function<qint64()>;

    static constexpr int TickMs = 1000;
    static constexpr qint64 MaxCatchUpMs = 10 * 1000;

    RundownSchedule(const Rundown &rundown, QObject *parent = nullptr);

    // Troca o relógio (testes) e recomeça a contar a partir dele.
    void setNow(Now now);
    // Confere agora (o timer chama a cada TickMs).
    void check();

signals:
    void due(fourclip::RundownBlockId block);
    void endDue(fourclip::RundownBlockId block);
    void itemDue(fourclip::RundownItemId item);

private:
    const Rundown &m_rundown;
    Now m_now;
    qint64 m_lastMs = 0;
    QTimer m_timer;
};

} // namespace fourclip
