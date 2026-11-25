#include "PlacarTexts.h"

#include "PeriodTexts.h"
#include "TeamColors.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QLocale>

#include <array>
#include <utility>

namespace fourclip::placar::PlacarTexts {

namespace {

constexpr std::array<std::pair<Sport, const char *>, 5> SportNames {{
    {Sport::Football, QT_TRANSLATE_NOOP("Placar", "Futebol")},
    {Sport::Futsal, QT_TRANSLATE_NOOP("Placar", "Futsal")},
    {Sport::Volleyball, QT_TRANSLATE_NOOP("Placar", "Vôlei")},
    {Sport::Basketball, QT_TRANSLATE_NOOP("Placar", "Basquete")},
    {Sport::Other, QT_TRANSLATE_NOOP("Placar", "Outro")},
}};

constexpr std::array<std::pair<const char *, const char *>, 12> ColorNames {{
    {"red", QT_TRANSLATE_NOOP("Placar", "Vermelho")},
    {"blue", QT_TRANSLATE_NOOP("Placar", "Azul")},
    {"green", QT_TRANSLATE_NOOP("Placar", "Verde")},
    {"yellow", QT_TRANSLATE_NOOP("Placar", "Amarelo")},
    {"orange", QT_TRANSLATE_NOOP("Placar", "Laranja")},
    {"purple", QT_TRANSLATE_NOOP("Placar", "Roxo")},
    {"maroon", QT_TRANSLATE_NOOP("Placar", "Grená")},
    {"sky", QT_TRANSLATE_NOOP("Placar", "Celeste")},
    {"pink", QT_TRANSLATE_NOOP("Placar", "Rosa")},
    {"black", QT_TRANSLATE_NOOP("Placar", "Preto")},
    {"white", QT_TRANSLATE_NOOP("Placar", "Branco")},
    {"gray", QT_TRANSLATE_NOOP("Placar", "Cinza")},
}};

Team withDefault(const Team &team, Side side)
{
    const Team fallback = defaultTeam(side);
    Team value = team;
    if (value.name.trimmed().isEmpty())
        value.name = fallback.name;
    if (value.shortName.trimmed().isEmpty())
        value.shortName = fallback.shortName;
    if (!value.color.isValid())
        value.color = fallback.color;
    return value;
}

// O começo do texto: a lista de períodos do esporte.
QString periodsHint(const GameSetup &setup)
{
    switch (setup.sport) {
    case Sport::Football:
    case Sport::Futsal: return translated(QT_TRANSLATE_NOOP("Placar", "1º tempo, intervalo, 2º tempo."));
    case Sport::Basketball: return translated(QT_TRANSLATE_NOOP("Placar", "4 quartos, com intervalo depois do 2º."));
    case Sport::Volleyball:
        return setup.bestOf == 3 ? translated(QT_TRANSLATE_NOOP("Placar", "Melhor de 3 sets."))
                                 : translated(QT_TRANSLATE_NOOP("Placar", "Melhor de 5 sets."));
    case Sport::Other:
        return setup.periods == 1 ? translated(QT_TRANSLATE_NOOP("Placar", "1 período."))
                                  : translated(QT_TRANSLATE_NOOP("Placar", "%1 períodos.")).arg(setup.periods);
    }
    return {};
}

// O que vale no esporte: relógio, extras e botões de ponto.
QString rulesHint(const GameSetup &setup)
{
    if (setup.sport == Sport::Volleyball)
        return translated(QT_TRANSLATE_NOOP("Placar", "Sem relógio. \"Próximo período\" dá o set a quem tem mais pontos."));
    if (setup.sport == Sport::Football && setup.direction == ClockDirection::Up)
        return translated(QT_TRANSLATE_NOOP("Placar", "O relógio do 2º tempo começa em %1:00, como na TV, e passa do fim com os acréscimos (+3). Prorrogação e pênaltis ficam em \"Ir para\", no painel."))
            .arg(setup.periodMinutes);
    const QString clock = setup.direction == ClockDirection::Down
        ? translated(QT_TRANSLATE_NOOP("Placar", "O relógio para sozinho em 0:00."))
        : translated(QT_TRANSLATE_NOOP("Placar", "O relógio conta para cima e passa do fim com os acréscimos."));
    if (setup.sport == Sport::Basketball)
        return translated(QT_TRANSLATE_NOOP("Placar", "%1 Pontos de +1, +2 e +3. Prorrogação fica em \"Ir para\"."))
            .arg(clock);
    if (setup.sport == Sport::Other)
        return clock;
    return translated(QT_TRANSLATE_NOOP("Placar", "%1 Prorrogação e pênaltis ficam em \"Ir para\", no painel.")).arg(clock);
}

// Dois números por time: o de fora (sets; pontos) e o de dentro, entre parênteses (pontos do
// set; pênaltis).
struct PairedScore
{
    int homeOuter = 0;
    int homeInner = 0;
    int awayInner = 0;
    int awayOuter = 0;
};

QString pairedScore(const ScoreboardView &view, const PairedScore &numbers)
{
    return QStringLiteral("%1 %2 (%3) × (%4) %5 %6")
        .arg(view.team(Side::Home).shortName, QString::number(numbers.homeOuter), QString::number(numbers.homeInner),
             QString::number(numbers.awayInner), QString::number(numbers.awayOuter), view.team(Side::Away).shortName);
}

} // namespace

QString translated(const char *text)
{
    return QCoreApplication::translate("Placar", text);
}

QString sportName(Sport sport)
{
    for (const auto &[candidate, name] : SportNames) {
        if (candidate == sport)
            return translated(name);
    }
    return {};
}

QString sportHint(Sport sport)
{
    const GameSetup defaults = SportRules::defaultsFor(sport);
    switch (sport) {
    case Sport::Football:
    case Sport::Futsal: return translated(QT_TRANSLATE_NOOP("Placar", "2 × %1 min")).arg(defaults.periodMinutes);
    case Sport::Basketball: return translated(QT_TRANSLATE_NOOP("Placar", "4 × %1 min")).arg(defaults.periodMinutes);
    case Sport::Volleyball: return translated(QT_TRANSLATE_NOOP("Placar", "Sets"));
    case Sport::Other: return translated(QT_TRANSLATE_NOOP("Placar", "Do seu jeito"));
    }
    return {};
}

QString colorLabel(const QString &colorKey)
{
    for (const auto &[key, name] : ColorNames) {
        if (colorKey == QLatin1String(key))
            return translated(name);
    }
    return {};
}

Team defaultTeam(Side side)
{
    if (side == Side::Home)
        return Team {translated(QT_TRANSLATE_NOOP("Placar", "Casa")), translated(QT_TRANSLATE_NOOP("Placar", "CAS")),
                     TeamColors::defaultFor(side)};
    return Team {translated(QT_TRANSLATE_NOOP("Placar", "Visitante")), translated(QT_TRANSLATE_NOOP("Placar", "VIS")),
                 TeamColors::defaultFor(side)};
}

Teams withDefaults(const Teams &teams)
{
    return Teams {withDefault(teams.at(0), Side::Home), withDefault(teams.at(1), Side::Away)};
}

QString setupHint(const GameSetup &setup)
{
    const GameSetup valid = setup.normalized();
    return QStringLiteral("%1 %2").arg(periodsHint(valid), rulesHint(valid));
}

ScoreboardView viewOf(const Match &match, qint64 nowMs)
{
    ScoreboardView view = ScoreboardView::of(match, nowMs);
    const Sport sport = match.setup().sport;
    view.periodLabel = PeriodTexts::label(sport, match.period());
    view.periodShort = PeriodTexts::shortLabel(sport, match.period());
    for (Side side : {Side::Home, Side::Away}) {
        TeamView &team = view.teams.at(sideIndex(side));
        if (team.shortName.isEmpty())
            team.shortName = defaultTeam(side).shortName;
        if (team.name.isEmpty())
            team.name = defaultTeam(side).name;
    }
    return view;
}

QString score(const ScoreboardView &view)
{
    const TeamScore &home = view.team(Side::Home).score;
    const TeamScore &away = view.team(Side::Away).score;
    if (view.usesSets)
        return pairedScore(view, {home.sets, home.points, away.points, away.sets});
    if (view.showsShootout)
        return pairedScore(view, {home.points, home.shootout, away.shootout, away.points});
    return QStringLiteral("%1 %2 × %3 %4")
        .arg(view.team(Side::Home).shortName, QString::number(home.points), QString::number(away.points),
             view.team(Side::Away).shortName);
}

QString timeOfDay(qint64 wallMs)
{
    return QLocale().toString(QDateTime::fromMSecsSinceEpoch(wallMs).time(), QLocale::ShortFormat);
}

QString status(const ScoreboardView &view)
{
    const QString text = QStringLiteral("%1 · %2").arg(score(view), view.periodLabel);
    if (view.clockVisible && !view.running)
        return translated(QT_TRANSLATE_NOOP("Placar", "%1 · relógio parado")).arg(text);
    return text;
}

} // namespace fourclip::placar::PlacarTexts
