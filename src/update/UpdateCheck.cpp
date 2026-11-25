#include "UpdateCheck.h"

#include "Logging.h"
#include "PackageSignature.h"
#include "UpdateFeed.h"
#include "UpdateFeedSignature.h"
#include "UpdateNetwork.h"

namespace fourclip {

UpdateCheck::UpdateCheck(UpdateNetwork &network, const UpdateConfig &config, QObject *parent)
    : QObject(parent)
    , m_network(network)
    , m_config(config)
{
}

void UpdateCheck::start()
{
    m_pending = 2;
    m_feed = m_network.fetch(m_config.feedUrl, UpdateFeed::MaxSize, this);
    m_signature = m_network.fetch(m_config.signatureUrl(), plugin::packages::PackageSignature::MaxFileSize, this);
    connect(m_feed, &UpdateTransfer::finished, this, &UpdateCheck::collect);
    connect(m_signature, &UpdateTransfer::finished, this, &UpdateCheck::collect);
}

void UpdateCheck::collect()
{
    if (--m_pending > 0)
        return;
    const Outcome outcome = evaluate();
    qCInfo(lcUpdates) << "Procura de atualização:" << outcome << m_release.version.toString();
    emit finished(outcome);
}

UpdateCheck::Outcome UpdateCheck::evaluate()
{
    for (const UpdateTransfer *transfer : {m_feed.get(), m_signature.get()}) {
        if (!transfer || transfer->failed()) {
            qCInfo(lcUpdates) << "Feed de atualização indisponível:" << (transfer ? transfer->errorText() : QString());
            return Outcome::Offline;
        }
    }
    const auto verified = UpdateFeedSignature::verify(m_feed->data(), m_signature->data(), m_config.keys);
    if (verified != UpdateFeedSignature::Result::Valid) {
        qCWarning(lcUpdates) << "Assinatura do feed recusada:" << int(verified);
        return Outcome::BadSignature;
    }
    return evaluateFeed(m_feed->data());
}

UpdateCheck::Outcome UpdateCheck::evaluateFeed(const QByteArray &feed)
{
    const UpdateFeed::Result parsed = UpdateFeed::parse(feed, m_config.platform);
    switch (parsed.status) {
    case UpdateFeed::Status::Invalid:
        return Outcome::BadFeed;
    case UpdateFeed::Status::NoPackage:
        return Outcome::NoUpdate;
    case UpdateFeed::Status::Ok:
        break;
    }
    m_release = parsed.release;
    return m_release.version > m_config.currentVersion ? Outcome::Found : Outcome::NoUpdate;
}

} // namespace fourclip
