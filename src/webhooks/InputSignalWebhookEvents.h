#pragma once

#include <QJsonObject>
#include <QObject>

namespace take {

class InputModel;
class InputSignalWatch;

// input.signal_lost e input.signal_restored: traduz o InputSignalWatch (que decide quando o
// sinal de um input Stream caiu e voltou) no `data` dos webhooks.
class InputSignalWebhookEvents : public QObject
{
    Q_OBJECT

public:
    InputSignalWebhookEvents(InputSignalWatch *watch, const InputModel *inputs, QObject *parent = nullptr);

signals:
    void occurred(const QString &event, const QJsonObject &data);

private:
    // {input, protocol, reconnecting}: reconnecting diz se o Take tenta voltar sozinho.
    QJsonObject lostData(int inputId) const;

    const InputModel *m_inputs = nullptr;
};

} // namespace take
