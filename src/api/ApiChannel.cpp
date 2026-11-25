#include "ApiChannel.h"

#include "ApiClientModel.h"

namespace fourclip {

ApiChannel::ApiChannel(Parts parts, QObject *parent)
    : QObject(parent)
    , m_parts(std::move(parts))
{
    connect(m_parts.clients, &ApiClientModel::countChanged, this, &ApiChannel::updateStatus);
}

void ApiChannel::setEnabled(bool on)
{
    ApiSettings next = *m_parts.config;
    next.*m_parts.spec.enabled = on;
    m_parts.request(next);
}

void ApiChannel::setPort(int port)
{
    if (!m_parts.config->acceptsPort(m_parts.spec.port, port))
        return;
    ApiSettings next = *m_parts.config;
    next.*m_parts.spec.port = port;
    m_parts.request(next);
}

QString ApiChannel::address() const
{
    return m_parts.spec.addressFormat.arg(m_host).arg(port());
}

void ApiChannel::setHost(const QString &host)
{
    if (host == m_host)
        return;
    m_host = host;
    emit addressChanged();
}

void ApiChannel::settingsApplied(const ApiSettings &previous)
{
    const bool enabledChanged = previous.*m_parts.spec.enabled != enabled();
    const bool portChanged = previous.*m_parts.spec.port != port();
    if (!enabledChanged && !portChanged)
        return;
    emit settingsChanged();
    restart();
    if (portChanged)
        emit addressChanged();
}

void ApiChannel::restart()
{
    m_parts.spec.server->close();
    m_outcome = {};
    if (enabled()) {
        m_outcome = m_parts.ensureToken() ? m_parts.spec.server->listen(port())
                                          : ListenOutcome{ListenOutcome::Kind::NoToken, {}};
    }
    updateStatus();
}

void ApiChannel::retryIfBlocked()
{
    const bool blocked
        = m_outcome.kind == ListenOutcome::Kind::PortInUse || m_outcome.kind == ListenOutcome::Kind::NoToken;
    if (enabled() && blocked)
        restart();
}

void ApiChannel::updateStatus()
{
    const bool running = m_parts.spec.server->isListening();
    const QString status = statusText();
    if (running == m_running && status == m_status)
        return;
    m_running = running;
    m_status = status;
    emit statusChanged();
}

QString ApiChannel::statusText() const
{
    if (!enabled())
        return tr("Desligado");
    switch (m_outcome.kind) {
    case ListenOutcome::Kind::PortInUse: return tr("Porta %1 em uso").arg(port());
    case ListenOutcome::Kind::Failed:
        return tr("Não foi possível abrir a porta %1: %2").arg(port()).arg(m_outcome.detail);
    case ListenOutcome::Kind::NoToken: return tr("Sem acesso ao token no cofre do sistema");
    case ListenOutcome::Kind::Listening: break;
    }
    return runningText();
}

// "Ligado" com quantos entraram por este protocolo (o HTTP não tem conexão aberta para contar).
QString ApiChannel::runningText() const
{
    const int clients = m_parts.spec.protocol.isEmpty() ? 0 : m_parts.clients->countFor(m_parts.spec.protocol);
    if (clients == 0)
        return tr("Ligado");
    return clients == 1 ? tr("Ligado · 1 conectado") : tr("Ligado · %1 conectados").arg(clients);
}

} // namespace fourclip
