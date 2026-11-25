#pragma once

#include "OutputWebhookEvents.h"
#include "SystemWebhookEvents.h"

#include <QObject>

namespace fourclip {

class ApiState;
class CloudUploadController;
class CloudWebhookEvents;
class InputModel;
class InputSignalWatch;
class SwitcherController;
class SwitcherWebhookEvents;

// Todos os eventos de webhook que o 4clip detecta, num sinal só. Cada área tem a sua peça
// (switcher pelo ApiState, saídas, projeto e sistema, nuvem); evento novo entra na peça da área e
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
        CloudUploadController *cloud = nullptr; // opcional: recording.uploaded e upload_failed
        InputSignalWatch *signalWatch = nullptr; // opcional: input.signal_lost e signal_restored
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
    CloudWebhookEvents *m_cloud = nullptr;
};

} // namespace fourclip
