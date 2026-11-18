#pragma once

#include "OutputWebhookEvents.h"
#include "SystemWebhookEvents.h"

#include <QObject>

namespace take {

class ApiState;
class InputModel;
class SwitcherController;
class SwitcherWebhookEvents;

// Todos os eventos de webhook que o Take detecta, num sinal só. Cada área tem a sua peça
// (switcher pelo ApiState, saídas, projeto e sistema); evento novo entra na peça da área e
// no catálogo (WebhookEvents).
class WebhookEventSource : public QObject
{
    Q_OBJECT

public:
    struct Parts
    {
        ApiState *state = nullptr;
        InputModel *inputs = nullptr;
        const SwitcherController *switcher = nullptr;
        OutputWebhookEvents::Parts output;
        SystemWebhookEvents::Parts system;
    };

    explicit WebhookEventSource(Parts parts, QObject *parent = nullptr);

    // Abrir um projeto troca inputs, program e overlays de uma vez: isso não vira
    // input.added/input.program (o evento é preset.loaded).
    void beginProjectChange();
    void endProjectChange();
    void announceStartup();

signals:
    void occurred(const QString &event, const QJsonObject &data);

private:
    SwitcherWebhookEvents *m_switcher = nullptr;
    OutputWebhookEvents *m_output = nullptr;
    SystemWebhookEvents *m_system = nullptr;
};

} // namespace take
