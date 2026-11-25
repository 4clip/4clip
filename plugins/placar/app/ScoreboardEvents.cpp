#include "ScoreboardEvents.h"

#include "PlacarTexts.h"
#include "PluginHost.h"

namespace fourclip::placar {

ScoreboardEvents::ScoreboardEvents(plugin::PluginHost *host)
    : m_host(host)
{
    Q_ASSERT(m_host);
}

plugin::Event ScoreboardEvents::declaration()
{
    plugin::Event event;
    event.name = Changed;
    event.label = PlacarTexts::translated(QT_TRANSLATE_NOOP("Placar", "Placar mudou"));
    event.when = PlacarTexts::translated(QT_TRANSLATE_NOOP("Placar", "Quando os pontos, o período ou os times do placar mudam."));
    event.group = QStringLiteral("input");
    event.example = {{QStringLiteral("home"), QStringLiteral("SED")},
                     {QStringLiteral("away"), QStringLiteral("VNV")},
                     {QStringLiteral("homePoints"), 2},
                     {QStringLiteral("awayPoints"), 1},
                     {QStringLiteral("period"), PlacarTexts::translated(QT_TRANSLATE_NOOP("Placar", "2º tempo"))},
                     {QStringLiteral("change"), QStringLiteral("points")}};
    return event;
}

QString ScoreboardEvents::changeKey(Change change)
{
    switch (change) {
    case Change::Points: return QStringLiteral("points");
    case Change::Period: return QStringLiteral("period");
    case Change::TeamData: return QStringLiteral("teams");
    case Change::Reset: return QStringLiteral("reset");
    case Change::Undo: return QStringLiteral("undo");
    case Change::None:
    case Change::ClockRun:
    case Change::ClockSet:
    case Change::Added:
    case Change::Resume: return {};
    }
    return {};
}

QVariantMap ScoreboardEvents::payload(const ScoreboardView &view, const QString &change)
{
    return {{QStringLiteral("home"), view.team(Side::Home).shortName},
            {QStringLiteral("away"), view.team(Side::Away).shortName},
            {QStringLiteral("homePoints"), view.team(Side::Home).score.points},
            {QStringLiteral("awayPoints"), view.team(Side::Away).score.points},
            {QStringLiteral("period"), view.periodLabel},
            {QStringLiteral("change"), change}};
}

void ScoreboardEvents::publish(Change change, const ScoreboardView &view)
{
    const QString key = changeKey(change);
    if (!key.isEmpty())
        m_host->publishEvent(Changed, payload(view, key));
}

} // namespace fourclip::placar
