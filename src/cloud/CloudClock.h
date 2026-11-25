#pragma once

#include <QDateTime>
#include <QElapsedTimer>
#include <QObject>

#include <functional>

namespace fourclip {

// Relógio e agenda do envio para a nuvem (limite de banda, novas tentativas, limpeza local).
// Interface para os testes avançarem o tempo sem esperar de verdade.
class CloudClock
{
public:
    virtual ~CloudClock() = default;

    virtual QDateTime now() const = 0;
    // Milissegundos de um relógio que só anda para a frente (não muda com o horário do sistema).
    virtual qint64 monotonicMs() const = 0;
    // Roda `task` depois de `delayMs`, na thread do Qt. Não roda se `context` sumir antes.
    virtual void schedule(qint64 delayMs, QObject *context, std::function<void()> task) = 0;
};

// O de verdade: relógio do sistema e QTimer::singleShot.
class QtCloudClock final : public CloudClock
{
public:
    QtCloudClock();

    QDateTime now() const override { return QDateTime::currentDateTime(); }
    qint64 monotonicMs() const override { return m_elapsed.elapsed(); }
    void schedule(qint64 delayMs, QObject *context, std::function<void()> task) override;

private:
    QElapsedTimer m_elapsed;
};

} // namespace fourclip
