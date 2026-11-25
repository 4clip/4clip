#include "ResumeNotice.h"

#include "ClockText.h"
#include "MapValues.h"
#include "PlacarTexts.h"

namespace fourclip::placar::ResumeNotice {

namespace {

const QString UidKey = QStringLiteral("uid");
const QString RevisionKey = QStringLiteral("revision");

qint64 revisionOf(const QVariantMap &game)
{
    return MapValues::nonNegative(game.value(RevisionKey), 0);
}

// "SED 2 × 1 VNV, 2º tempo"
QString summaryOf(const QVariantMap &game)
{
    const ScoreboardView view = PlacarTexts::viewOf(Match::fromMap(game), 0);
    return QStringLiteral("%1, %2").arg(PlacarTexts::score(view), view.periodLabel);
}

QVariantMap noticeMap(const QString &kind, const QString &text, const QString &primary, const QString &secondary)
{
    return {{QStringLiteral("kind"), kind},
            {QStringLiteral("text"), text},
            {QStringLiteral("primary"), primary},
            {QStringLiteral("secondary"), secondary}};
}

QVariantMap newerMap(const ResumeOffer &offer)
{
    const QString at = PlacarTexts::timeOfDay(MatchMap::savedClock(offer.newer).savedAtMs);
    return noticeMap(
        QStringLiteral("newer"),
        PlacarTexts::translated(QT_TRANSLATE_NOOP("Placar", "Este jogo tem um placar mais novo salvo neste computador às %1: %2."))
            .arg(at, summaryOf(offer.newer)),
        PlacarTexts::translated(QT_TRANSLATE_NOOP("Placar", "Usar o mais novo")), PlacarTexts::translated(QT_TRANSLATE_NOOP("Placar", "Manter o do preset")));
}

// O botão diz o que acontece: o progressivo soma (+3:05), o regressivo desconta (−3:05).
QString catchUpLabel(const ResumeOffer &offer)
{
    const QString stopped = ClockText::of(offer.stoppedMs);
    if (offer.direction == ClockDirection::Down)
        return PlacarTexts::translated(QT_TRANSLATE_NOOP("Placar", "Descontar o tempo parado (−%1)")).arg(stopped);
    return PlacarTexts::translated(QT_TRANSLATE_NOOP("Placar", "Somar o tempo parado (+%1)")).arg(stopped);
}

QVariantMap runningMap(const ResumeOffer &offer)
{
    return noticeMap(
        QStringLiteral("running"),
        PlacarTexts::translated(QT_TRANSLATE_NOOP("Placar", "O relógio estava correndo quando o placar foi salvo, às %1. Ele voltou parado."))
            .arg(PlacarTexts::timeOfDay(offer.clock.savedAtMs)),
        PlacarTexts::translated(QT_TRANSLATE_NOOP("Placar", "Continuar de %1")).arg(ClockText::of(offer.clock.ms)),
        catchUpLabel(offer));
}

} // namespace

ResumeOffer onOpen(const QVariantMap &presetGame, const QVariantMap &recovered, qint64 wallNowMs)
{
    const QString uid = presetGame.value(UidKey).toString();
    if (!recovered.isEmpty() && !uid.isEmpty() && recovered.value(UidKey).toString() == uid
        && revisionOf(recovered) > revisionOf(presetGame)) {
        ResumeOffer offer;
        offer.kind = ResumeOffer::Kind::Newer;
        offer.newer = recovered;
        return offer;
    }
    return runningClock(presetGame, wallNowMs);
}

ResumeOffer runningClock(const QVariantMap &game, qint64 wallNowMs)
{
    const SavedClock clock = MatchMap::savedClock(game);
    const qint64 stopped = wallNowMs - clock.savedAtMs;
    if (!clock.running || clock.savedAtMs <= 0 || stopped < 0 || stopped >= MaxStoppedMs)
        return {};
    ResumeOffer offer;
    offer.kind = ResumeOffer::Kind::Running;
    offer.clock = clock;
    offer.stoppedMs = stopped;
    offer.direction = GameSetup::fromMap(game.value(QStringLiteral("setup")).toMap()).direction;
    return offer;
}

qint64 catchUpMs(const ResumeOffer &offer)
{
    return offer.direction == ClockDirection::Down ? -offer.stoppedMs : offer.stoppedMs;
}

QVariantMap toMap(const ResumeOffer &offer)
{
    switch (offer.kind) {
    case ResumeOffer::Kind::Newer: return newerMap(offer);
    case ResumeOffer::Kind::Running: return runningMap(offer);
    case ResumeOffer::Kind::None: return {};
    }
    return {};
}

} // namespace fourclip::placar::ResumeNotice
