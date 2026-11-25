#include "ScoreboardController.h"

#include "ClockText.h"
#include "ControllerMaps.h"
#include "MatchHub.h"
#include "OnAirWatch.h"
#include "PlacarTexts.h"

#include <QColor>

#include <optional>

namespace fourclip::placar {

ScoreboardController::ScoreboardController(MatchHub *hub, OnAirWatch *onAir, QObject *parent)
    : QObject(parent)
    , m_hub(hub)
    , m_onAir(onAir)
{
    Q_ASSERT(hub);
    connect(hub, &MatchHub::changed, this, [this] {
        emit matchChanged();
        emit clockTextChanged();
    });
    connect(hub, &MatchHub::clockTicked, this, &ScoreboardController::clockTextChanged);
    connect(hub, &MatchHub::resumeNoticeChanged, this, &ScoreboardController::resumeNoticeChanged);
    connect(hub, &MatchHub::looksChanged, this, &ScoreboardController::looksChanged);
    if (onAir) {
        connect(onAir, &OnAirWatch::changed, this, &ScoreboardController::onAirChanged);
        connect(hub, &MatchHub::changed, onAir, &OnAirWatch::check); // inputs que entram e saem
    }
}

bool ScoreboardController::hasMatch() const
{
    return m_hub && m_hub->hasMatch();
}

QString ScoreboardController::sport() const
{
    return hasMatch() ? SportKeys::key(m_hub->match().setup().sport) : QString();
}

QVariantMap ScoreboardController::setup() const
{
    return hasMatch() ? m_hub->match().setup().toMap() : QVariantMap();
}

QVariantMap ScoreboardController::home() const
{
    return teamMap(Side::Home);
}

QVariantMap ScoreboardController::away() const
{
    return teamMap(Side::Away);
}

// {name, short, color, points, sets, shootout, inPlay, canRemove}: inPlay é o número que +1/−1
// mexem agora; canRemove, se o −1 vale agora.
QVariantMap ScoreboardController::teamMap(Side side) const
{
    if (!hasMatch())
        return {};
    QVariantMap map = ControllerMaps::team(m_hub->view(), side);
    map.insert(QStringLiteral("inPlay"), m_hub->match().pointsInPlay(side));
    map.insert(QStringLiteral("canRemove"), m_hub->match().canRemovePoint(side));
    return map;
}

QVariantList ScoreboardController::pointButtons() const
{
    return hasMatch() ? ControllerMaps::pointButtons(m_hub->match().rules()) : QVariantList();
}

bool ScoreboardController::canChangePoints() const
{
    return hasMatch() && m_hub->match().canChangePoints();
}

bool ScoreboardController::canGoNext() const
{
    return hasMatch() && m_hub->match().canGoNext();
}

bool ScoreboardController::canGoBack() const
{
    return hasMatch() && m_hub->match().canGoBack();
}

QString ScoreboardController::periodLabel() const
{
    return hasMatch() ? m_hub->view().periodLabel : QString();
}

QString ScoreboardController::periodKind() const
{
    return hasMatch() ? periodKindKey(m_hub->match().period().kind) : QString();
}

int ScoreboardController::periodIndex() const
{
    return hasMatch() ? m_hub->match().periodIndex() : -1;
}

QVariantList ScoreboardController::periods() const
{
    return hasMatch() ? ControllerMaps::periods(m_hub->match()) : QVariantList();
}

bool ScoreboardController::hasClock() const
{
    return hasMatch() && m_hub->match().periodHasClock();
}

bool ScoreboardController::clockRunning() const
{
    return hasMatch() && m_hub->match().clock().running();
}

QString ScoreboardController::clockText() const
{
    return hasClock() ? ClockText::of(m_hub->match().clockDisplayMs(m_hub->nowMs())) : QString();
}

bool ScoreboardController::allowsAddedTime() const
{
    return hasMatch() && m_hub->match().allowsAddedTimeNow();
}

int ScoreboardController::added() const
{
    return hasMatch() ? m_hub->match().addedMinutes() : 0;
}

QVariantList ScoreboardController::setScores() const
{
    return hasMatch() ? ControllerMaps::setScores(m_hub->match().setScores()) : QVariantList();
}

bool ScoreboardController::usesSets() const
{
    return hasMatch() && m_hub->match().rules().usesSets;
}

bool ScoreboardController::showsShootout() const
{
    return hasMatch() && m_hub->view().showsShootout;
}

bool ScoreboardController::canUndo() const
{
    return hasMatch() && m_hub->canUndo();
}

QVariantList ScoreboardController::sportOptions() const
{
    return ControllerMaps::sportOptions();
}

QVariantList ScoreboardController::teamColors() const
{
    return ControllerMaps::teamColors();
}

QVariantMap ScoreboardController::setupLimits() const
{
    return ControllerMaps::setupLimits();
}

QVariantMap ScoreboardController::looks() const
{
    return m_hub ? m_hub->looks() : QVariantMap();
}

QVariantMap ScoreboardController::resumeNotice() const
{
    return m_hub ? m_hub->resumeNotice() : QVariantMap();
}

QString ScoreboardController::onAirText() const
{
    return m_onAir ? m_onAir->text() : PlacarTexts::translated(QT_TRANSLATE_NOOP("Placar", "Fora do ar"));
}

bool ScoreboardController::onAir() const
{
    return m_onAir && m_onAir->any();
}

void ScoreboardController::setWindowOpen(bool open)
{
    if (m_windowOpen == open)
        return;
    m_windowOpen = open;
    if (m_onAir)
        m_onAir->setActive(open);
    emit windowOpenChanged();
}

bool ScoreboardController::addPoints(const QString &side, int delta)
{
    const std::optional<Side> chosen = sideOf(side);
    return chosen && m_hub && m_hub->edit([&](MatchEditor &editor) { return editor.addPoints(*chosen, delta); });
}

bool ScoreboardController::toggleClock()
{
    return m_hub && m_hub->edit([](MatchEditor &editor) { return editor.toggleClock(); });
}

bool ScoreboardController::adjustClock(int deltaMs)
{
    return m_hub && m_hub->edit([&](MatchEditor &editor) { return editor.adjustClock(deltaMs); });
}

bool ScoreboardController::setClockText(const QString &text)
{
    const std::optional<qint64> ms = ClockText::parse(text);
    return ms && m_hub && m_hub->edit([&](MatchEditor &editor) { return editor.setClock(*ms); });
}

bool ScoreboardController::addAdded(int delta)
{
    return m_hub && m_hub->edit([&](MatchEditor &editor) { return editor.addAdded(delta); });
}

bool ScoreboardController::nextPeriod()
{
    return m_hub && m_hub->edit([](MatchEditor &editor) { return editor.nextPeriod(); });
}

bool ScoreboardController::previousPeriod()
{
    return m_hub && m_hub->edit([](MatchEditor &editor) { return editor.previousPeriod(); });
}

bool ScoreboardController::goToPeriod(int index)
{
    return m_hub && m_hub->edit([&](MatchEditor &editor) { return editor.goToPeriod(index); });
}

bool ScoreboardController::undo()
{
    return m_hub && m_hub->edit([](MatchEditor &editor) { return editor.undo(); });
}

bool ScoreboardController::reset()
{
    return m_hub && m_hub->edit([](MatchEditor &editor) { return editor.reset(); });
}

bool ScoreboardController::setTeam(const QString &side, const QString &name, const QString &shortName,
                                   const QString &color)
{
    const std::optional<Side> chosen = sideOf(side);
    if (!chosen || !hasMatch())
        return false;
    const QColor parsed = QColor::fromString(color);
    const Team team {name, shortName, parsed.isValid() ? parsed : m_hub->match().team(*chosen).color};
    return m_hub->edit([&](MatchEditor &editor) { return editor.setTeam(*chosen, team); });
}

bool ScoreboardController::setSetup(const QVariantMap &values)
{
    const GameSetup chosen = GameSetup::fromMap(values);
    return m_hub && m_hub->edit([&](MatchEditor &editor) { return editor.changeSetup(chosen); });
}

bool ScoreboardController::matchStarted() const
{
    return hasMatch() && m_hub->match().hasStarted(m_hub->nowMs());
}

bool ScoreboardController::changesSetup(const QVariantMap &values) const
{
    return hasMatch() && GameSetup::fromMap(values).normalized() != m_hub->match().setup();
}

bool ScoreboardController::resolveResume(const QString &choice)
{
    if (!m_hub)
        return false;
    if (choice == QLatin1String("primary"))
        return m_hub->resolveResume(MatchHub::ResumeChoice::Primary);
    if (choice == QLatin1String("secondary"))
        return m_hub->resolveResume(MatchHub::ResumeChoice::Secondary);
    return false;
}

QVariantMap ScoreboardController::inputLook(int inputId) const
{
    return m_hub && m_hub->contains(inputId) ? m_hub->lookOf(inputId).toMap() : QVariantMap();
}

void ScoreboardController::setInputLook(int inputId, const QString &layout, const QString &corner)
{
    if (!m_hub || !m_hub->contains(inputId))
        return;
    const ScoreboardLook current = m_hub->lookOf(inputId);
    ScoreboardLook look;
    look.layout = ScoreboardLook::layoutOf(layout).value_or(current.layout);
    look.corner = ScoreboardLook::cornerOf(corner).value_or(current.corner);
    m_hub->setLook(inputId, look);
}

QVariantMap ScoreboardController::draftInfo() const
{
    return ControllerMaps::draftInfo(hasMatch() ? std::optional<ScoreboardView>(m_hub->view()) : std::nullopt);
}

QVariantMap ScoreboardController::sportDefaults(const QString &sportKey) const
{
    return SportRules::defaultsFor(SportKeys::sportOf(sportKey).value_or(Sport::Football)).toMap();
}

QVariantMap ScoreboardController::setupFields(const QString &sportKey) const
{
    return ControllerMaps::setupFields(SportKeys::sportOf(sportKey).value_or(Sport::Football));
}

QString ScoreboardController::setupHint(const QVariantMap &values) const
{
    return PlacarTexts::setupHint(GameSetup::fromMap(values));
}

QString ScoreboardController::normalizedColor(const QString &text) const
{
    QString value = text.trimmed();
    if (!value.isEmpty() && !value.startsWith(QLatin1Char('#')))
        value.prepend(QLatin1Char('#'));
    const QColor color = QColor::fromString(value);
    return color.isValid() && value.size() == 7 ? color.name(QColor::HexRgb).toUpper() : QString();
}

void ScoreboardController::retranslate()
{
    emit languageChanged();
    emit matchChanged();
    emit clockTextChanged();
    emit onAirChanged();
}

} // namespace fourclip::placar
