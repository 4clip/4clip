#pragma once

#include <QDateTime>
#include <QObject>

#include <functional>

namespace fourclip {

// Relógio e agenda dos webhooks (tentativas 10/30/90 s, horário das entregas). Interface para
// os testes avançarem o tempo sem esperar segundos reais.
class WebhookScheduler
{
public:
    virtual ~WebhookScheduler() = default;

    virtual QDateTime now() const = 0;
    // Roda `task` depois de `delayMs`, na thread do Qt. Não roda se `context` sumir antes.
    virtual void schedule(int delayMs, QObject *context, std::function<void()> task) = 0;
};

// O de verdade: QTimer::singleShot e o relógio do sistema.
class QtWebhookScheduler final : public WebhookScheduler
{
public:
    QDateTime now() const override { return QDateTime::currentDateTime(); }
    void schedule(int delayMs, QObject *context, std::function<void()> task) override;
};

} // namespace fourclip
