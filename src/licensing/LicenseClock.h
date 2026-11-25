#pragma once

#include <QDateTime>

#include <functional>

namespace fourclip {

// Hora usada para conferir a licença. Guarda a maior hora já vista (do relógio e do servidor):
// atrasar o relógio do computador não estende a licença, porque a conta usa essa marca.
// Adiantar só encurta. A marca vai para o disco junto com a licença (LicenseStorage).
class LicenseClock
{
public:
    using Source = std::function<QDateTime()>;

    explicit LicenseClock(Source system);

    QDateTime now() const;
    // O relógio do computador está mais de uma hora atrás do que já foi visto.
    bool systemClockBehind() const;
    void observe(const QDateTime &time);
    QDateTime highWater() const { return m_highWater; }

private:
    Source m_system;
    QDateTime m_highWater;
};

} // namespace fourclip
