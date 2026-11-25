#pragma once

#include <QObject>
#include <QTimer>

namespace fourclip::placar {

// Batida do relógio do jogo: um QTimer de 250 ms que só roda com o relógio correndo (parado, não
// acorda o processo). Quem recebe `ticked` decide se o segundo mostrado virou (MatchHub::tick).
class ClockTicker : public QObject
{
    Q_OBJECT

public:
    static constexpr int IntervalMs = 250;

    explicit ClockTicker(QObject *parent = nullptr);

    void start();
    void stop();
    bool isActive() const { return m_timer.isActive(); }

signals:
    void ticked();

private:
    QTimer m_timer;
};

} // namespace fourclip::placar
