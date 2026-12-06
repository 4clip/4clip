#pragma once

#include "StallTally.h"

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>

namespace fourclip {

// Vigia da thread da interface: um relógio de 50 ms que mede quanto cada tique chega atrasado.
// Uma vez por segundo, se houve travada (StallTally::StallMs), uma linha no log com a maior e
// quantas. Serve para achar no 4clip.log do computador da igreja o que trava (com a hora, cruzar
// com o que o operador fazia), sem precisar de um perfilador lá.
class UiStallWatch : public QObject
{
    Q_OBJECT

public:
    explicit UiStallWatch(QObject *parent = nullptr);

private:
    static constexpr int TickMs = 50;
    static constexpr qint64 ReportMs = 1000;

    void tick();
    void report();

    QTimer m_timer;
    QElapsedTimer m_clock;
    qint64 m_lastTickMs = 0;
    qint64 m_lastReportMs = 0;
    StallTally m_tally;
};

} // namespace fourclip
