#include "ResumeFlow.h"

#include <utility>

namespace fourclip::placar {

namespace {

QString uidOf(const QVariantMap &game)
{
    return game.value(QStringLiteral("uid")).toString();
}

} // namespace

ResumeFlow::ResumeFlow(std::unique_ptr<RecoveryStore> store, QObject *parent)
    : QObject(parent)
    , m_store(std::move(store))
{
    Q_ASSERT(m_store);
}

void ResumeFlow::open(const QVariantMap &presetGame, qint64 wallMs)
{
    setOffer(ResumeNotice::onOpen(presetGame, m_store->find(uidOf(presetGame)), wallMs));
}

void ResumeFlow::record(const QVariantMap &game, qint64 wallMs)
{
    m_store->save(game, wallMs);
    setOffer({});
}

void ResumeFlow::askAboutClock(const QVariantMap &game, qint64 wallMs)
{
    setOffer(ResumeNotice::runningClock(game, wallMs));
}

void ResumeFlow::clear()
{
    setOffer({});
}

ResumeFlow::Step ResumeFlow::resolve(Choice choice, const QVariantMap &presetGame, qint64 wallMs)
{
    const ResumeOffer offer = m_offer;
    const bool primary = choice == Choice::Primary;
    switch (offer.kind) {
    case ResumeOffer::Kind::None: return {};
    case ResumeOffer::Kind::Newer:
        if (primary)
            return {Step::Kind::UseGame, offer.newer, 0};
        m_store->save(presetGame, wallMs); // o do preset passa a ser o mais novo daqui
        askAboutClock(presetGame, wallMs);
        return {Step::Kind::Done, {}, 0};
    case ResumeOffer::Kind::Running:
        setOffer({});
        if (primary)
            return {Step::Kind::Done, {}, 0}; // continua do tempo gravado, parado
        return {Step::Kind::AdjustClock, {}, ResumeNotice::catchUpMs(offer)};
    }
    return {};
}

void ResumeFlow::retranslate()
{
    if (hasNotice())
        emit noticeChanged();
}

void ResumeFlow::setOffer(const ResumeOffer &offer)
{
    const bool had = hasNotice();
    m_offer = offer;
    if (had || hasNotice())
        emit noticeChanged();
}

} // namespace fourclip::placar
