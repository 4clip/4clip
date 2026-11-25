#include "StreamConnectionTest.h"

#include "StreamingController.h"

namespace fourclip {

namespace {

constexpr int MsPerSecond = 1000;

QVariantMap entryMap(const QString &state, const QString &message)
{
    return {{QStringLiteral("state"), state}, {QStringLiteral("message"), message}};
}

} // namespace

StreamConnectionTest::StreamConnectionTest(const StreamingController *streaming, int timeoutMs, QObject *parent)
    : QObject(parent)
    , m_streaming(streaming)
    , m_timeoutMs(timeoutMs)
{
    Q_ASSERT(streaming);
    connect(streaming, &StreamingController::changed, this, &StreamConnectionTest::onDestinationsChanged);
}

QVariantMap StreamConnectionTest::results() const
{
    QVariantMap map;
    for (auto it = m_entries.cbegin(); it != m_entries.cend(); ++it) {
        if (it->probe)
            map.insert(it.key(), entryMap(QStringLiteral("testing"), tr("Conectando ao servidor…")));
        else
            map.insert(it.key(), entryMap(it->result.outcome == RtmpProbe::Outcome::Reachable ? QStringLiteral("ok")
                                                                                              : QStringLiteral("failed"),
                                          message(it->result)));
    }
    return map;
}

bool StreamConnectionTest::testing(const QString &destinationId) const
{
    const auto it = m_entries.constFind(destinationId);
    return it != m_entries.cend() && it->probe;
}

void StreamConnectionTest::test(const QString &destinationId)
{
    const std::optional<QString> server = serverOf(destinationId);
    if (!server || testing(destinationId))
        return;
    auto *probe = new RtmpProbe(m_timeoutMs, this);
    Entry &entry = m_entries[destinationId];
    entry.probe = probe;
    entry.server = *server;
    entry.result = {};
    connect(probe, &RtmpProbe::finished, this,
            [this, destinationId](const RtmpProbe::Result &result) { onFinished(destinationId, result); });
    emit resultsChanged();
    probe->start(QUrl(*server));
}

std::optional<QString> StreamConnectionTest::serverOf(const QString &destinationId) const
{
    for (const StreamDestination &destination : m_streaming->settings().destinations) {
        if (destination.id == destinationId)
            return destination.effectiveServer();
    }
    return std::nullopt;
}

void StreamConnectionTest::onFinished(const QString &destinationId, const RtmpProbe::Result &result)
{
    const auto it = m_entries.find(destinationId);
    if (it == m_entries.end())
        return;
    if (it->probe) {
        it->probe->deleteLater();
        it->probe = nullptr;
    }
    it->result = result;
    emit resultsChanged();
}

void StreamConnectionTest::onDestinationsChanged()
{
    bool dropped = false;
    for (auto it = m_entries.begin(); it != m_entries.end();) {
        const std::optional<QString> server = serverOf(it.key());
        if (server && *server == it->server) {
            ++it;
            continue;
        }
        if (it->probe) {
            it->probe->abort();
            it->probe->deleteLater();
        }
        it = m_entries.erase(it);
        dropped = true;
    }
    if (dropped)
        emit resultsChanged();
}

QString StreamConnectionTest::message(const RtmpProbe::Result &result) const
{
    switch (result.outcome) {
    case RtmpProbe::Outcome::Reachable:
        return tr("Servidor respondeu em %1 ms. A chave só é conferida ao transmitir.").arg(result.elapsedMs);
    case RtmpProbe::Outcome::InvalidAddress:
        return tr("Informe a URL do servidor, começando com rtmp:// ou rtmps://.");
    case RtmpProbe::Outcome::HostNotFound: return tr("Servidor não encontrado. Confira o endereço e a internet.");
    case RtmpProbe::Outcome::Refused: return tr("O servidor recusou a conexão. Confira o endereço e a porta.");
    case RtmpProbe::Outcome::Unreachable: return tr("Não deu para chegar ao servidor. Confira a internet.");
    case RtmpProbe::Outcome::TlsFailed: return tr("A conexão segura (RTMPS) com o servidor falhou.");
    case RtmpProbe::Outcome::NotRtmp: return tr("Algo respondeu nesse endereço, mas não é um servidor RTMP.");
    case RtmpProbe::Outcome::TimedOut:
        return tr("O servidor não respondeu em %1 s.").arg(m_timeoutMs / MsPerSecond);
    }
    return {};
}

} // namespace fourclip
