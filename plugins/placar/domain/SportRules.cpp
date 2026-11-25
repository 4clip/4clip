#include "SportRules.h"

namespace fourclip::placar {

namespace {

constexpr int FootballExtraMinutes = 15;
constexpr int ShortExtraMinutes = 5; // futsal e basquete
constexpr int BasketballExtras = 3;

// Monta a lista de períodos; com relógio acumulado, cada período começa onde o anterior acabou.
class PeriodList
{
public:
    explicit PeriodList(bool cumulative)
        : m_cumulative(cumulative)
    {
    }

    PeriodList &add(PeriodKind kind, int number, int minutes = 0)
    {
        const qint64 length = minutes * MinuteMs;
        m_periods.append(Period {kind, number, length, m_cumulative ? m_clockMs : 0});
        m_clockMs += length;
        return *this;
    }

    QList<Period> finish()
    {
        add(PeriodKind::End, 1);
        return m_periods;
    }

private:
    bool m_cumulative = false;
    qint64 m_clockMs = 0;
    QList<Period> m_periods;
};

// Futebol e futsal: 1º tempo, intervalo, 2º tempo, prorrogação em dois tempos e pênaltis.
QList<Period> halves(const GameSetup &setup, bool cumulative, int extraMinutes)
{
    return PeriodList(cumulative)
        .add(PeriodKind::Regular, 1, setup.periodMinutes)
        .add(PeriodKind::Break, 1)
        .add(PeriodKind::Regular, 2, setup.periodMinutes)
        .add(PeriodKind::Extra, 1, extraMinutes)
        .add(PeriodKind::Extra, 2, extraMinutes)
        .add(PeriodKind::Shootout, 1)
        .finish();
}

QList<Period> quarters(const GameSetup &setup)
{
    PeriodList list(false);
    list.add(PeriodKind::Regular, 1, setup.periodMinutes).add(PeriodKind::Regular, 2, setup.periodMinutes);
    list.add(PeriodKind::Break, 1);
    list.add(PeriodKind::Regular, 3, setup.periodMinutes).add(PeriodKind::Regular, 4, setup.periodMinutes);
    for (int extra = 1; extra <= BasketballExtras; ++extra)
        list.add(PeriodKind::Extra, extra, ShortExtraMinutes);
    return list.finish();
}

QList<Period> numbered(int count, int minutes)
{
    PeriodList list(false);
    for (int number = 1; number <= count; ++number)
        list.add(PeriodKind::Regular, number, minutes);
    return list.finish();
}

QList<Period> periodsOf(const GameSetup &setup)
{
    switch (setup.sport) {
    case Sport::Football: // relógio acumulado, como na TV: o 2º tempo começa em 45:00
        return halves(setup, setup.direction == ClockDirection::Up, FootballExtraMinutes);
    case Sport::Futsal: return halves(setup, false, ShortExtraMinutes);
    case Sport::Volleyball: return numbered(setup.bestOf, 0);
    case Sport::Basketball: return quarters(setup);
    case Sport::Other: return numbered(setup.periods, setup.periodMinutes);
    }
    return numbered(1, setup.periodMinutes);
}

} // namespace

QString periodKindKey(PeriodKind kind)
{
    switch (kind) {
    case PeriodKind::Regular: return QStringLiteral("regular");
    case PeriodKind::Break: return QStringLiteral("break");
    case PeriodKind::Extra: return QStringLiteral("extra");
    case PeriodKind::Shootout: return QStringLiteral("shootout");
    case PeriodKind::End: return QStringLiteral("end");
    }
    return QStringLiteral("regular");
}

SportRules SportRules::of(const GameSetup &setup)
{
    const GameSetup valid = setup.normalized();
    SportRules rules;
    rules.periods = periodsOf(valid);
    rules.pointButtons = valid.sport == Sport::Basketball ? QList<int> {1, 2, 3} : QList<int> {1};
    rules.hasClock = valid.sport != Sport::Volleyball;
    rules.usesSets = valid.sport == Sport::Volleyball;
    rules.allowsAddedTime = rules.hasClock && valid.direction == ClockDirection::Up;
    return rules;
}

GameSetup SportRules::defaultsFor(Sport sport)
{
    switch (sport) {
    case Sport::Football: return GameSetup {Sport::Football, 45, ClockDirection::Up, 5, 2};
    case Sport::Futsal: return GameSetup {Sport::Futsal, 20, ClockDirection::Down, 5, 2};
    case Sport::Volleyball: return GameSetup {Sport::Volleyball, 20, ClockDirection::Up, 5, 2};
    case Sport::Basketball: return GameSetup {Sport::Basketball, 10, ClockDirection::Down, 5, 2};
    case Sport::Other: return GameSetup {Sport::Other, 20, ClockDirection::Up, 5, 2};
    }
    return GameSetup {};
}

} // namespace fourclip::placar
