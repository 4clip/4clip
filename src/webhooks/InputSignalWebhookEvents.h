#pragma once

#include <QJsonObject>
#include <QObject>

namespace fourclip {

class InputModel;
class InputSignalWatch;

// input.signal_lost, input.signal_restored e input.signal_failed: traduz o InputSignalWatch (que
// decide quando o sinal de um input Stream caiu, voltou ou falhou) no `data` dos webhooks.
class InputSignalWebhookEvents : public QObject
{
    Q_OBJECT

public:
    InputSignalWebhookEvents(InputSignalWatch *watch, const InputModel *inputs, QObject *parent = nullptr);

signals:
    void occurred(const QString &event, const QJsonObject &data);

private:
    // {input, protocol, reconnecting}: reconnecting diz se o 4clip tenta voltar sozinho.
    QJsonObject lostData(int inputId) const;
    // {input, reason, port, address?}: reason como na API ("port_in_use", "address_missing"); port,
    // a porta em que ele escuta; address, o endereço de "Escutar em" (só numa interface só).
    QJsonObject failedData(int inputId, int signal) const;

    const InputModel *m_inputs = nullptr;
};

} // namespace fourclip
