#include "PeriodTexts.h"

#include <QCoreApplication>

#include <array>

namespace fourclip::placar::PeriodTexts {

namespace {

// Contexto explícito (QT_TRANSLATE_NOOP): o lupdate grava o mesmo que o translate procura.
QString translated(const char *text)
{
    return QCoreApplication::translate("Placar", text);
}

// Textos por número (1, 2, 3…): passou do fim, fica o último.
template<std::size_t Size>
QString numbered(const std::array<const char *, Size> &texts, int number)
{
    const std::size_t index = std::size_t(qBound(1, number, int(Size)) - 1);
    return translated(texts.at(index));
}

constexpr std::array<const char *, 2> Halves {QT_TRANSLATE_NOOP("Placar", "1º tempo"),
                                              QT_TRANSLATE_NOOP("Placar", "2º tempo")};
constexpr std::array<const char *, 2> ExtraHalves {QT_TRANSLATE_NOOP("Placar", "Prorrogação · 1º tempo"),
                                                   QT_TRANSLATE_NOOP("Placar", "Prorrogação · 2º tempo")};
constexpr std::array<const char *, 4> Quarters {
    QT_TRANSLATE_NOOP("Placar", "1º quarto"), QT_TRANSLATE_NOOP("Placar", "2º quarto"),
    QT_TRANSLATE_NOOP("Placar", "3º quarto"), QT_TRANSLATE_NOOP("Placar", "4º quarto")};
constexpr std::array<const char *, 3> Overtimes {QT_TRANSLATE_NOOP("Placar", "Prorrogação"),
                                                 QT_TRANSLATE_NOOP("Placar", "Prorrogação 2"),
                                                 QT_TRANSLATE_NOOP("Placar", "Prorrogação 3")};
constexpr std::array<const char *, 5> Sets {
    QT_TRANSLATE_NOOP("Placar", "1º set"), QT_TRANSLATE_NOOP("Placar", "2º set"), QT_TRANSLATE_NOOP("Placar", "3º set"),
    QT_TRANSLATE_NOOP("Placar", "4º set"), QT_TRANSLATE_NOOP("Placar", "5º set")};
constexpr std::array<const char *, 4> OtherPeriods {
    QT_TRANSLATE_NOOP("Placar", "1º período"), QT_TRANSLATE_NOOP("Placar", "2º período"),
    QT_TRANSLATE_NOOP("Placar", "3º período"), QT_TRANSLATE_NOOP("Placar", "4º período")};

constexpr std::array<const char *, 2> HalvesShort {QT_TRANSLATE_NOOP("Placar", "1T"), QT_TRANSLATE_NOOP("Placar", "2T")};
constexpr std::array<const char *, 2> ExtraHalvesShort {QT_TRANSLATE_NOOP("Placar", "PR1"),
                                                        QT_TRANSLATE_NOOP("Placar", "PR2")};
constexpr std::array<const char *, 4> QuartersShort {QT_TRANSLATE_NOOP("Placar", "Q1"), QT_TRANSLATE_NOOP("Placar", "Q2"),
                                                     QT_TRANSLATE_NOOP("Placar", "Q3"), QT_TRANSLATE_NOOP("Placar", "Q4")};
constexpr std::array<const char *, 3> OvertimesShort {QT_TRANSLATE_NOOP("Placar", "PR"), QT_TRANSLATE_NOOP("Placar", "PR2"),
                                                      QT_TRANSLATE_NOOP("Placar", "PR3")};

// Futebol e futsal (tempos), basquete (quartos), vôlei (sets) e outro esporte (períodos).
QString regularLabel(Sport sport, int number)
{
    switch (sport) {
    case Sport::Football:
    case Sport::Futsal: return numbered(Halves, number);
    case Sport::Basketball: return numbered(Quarters, number);
    case Sport::Volleyball: return numbered(Sets, number);
    case Sport::Other: return numbered(OtherPeriods, number);
    }
    return numbered(OtherPeriods, number);
}

QString regularShort(Sport sport, int number)
{
    switch (sport) {
    case Sport::Football:
    case Sport::Futsal: return numbered(HalvesShort, number);
    case Sport::Basketball: return numbered(QuartersShort, number);
    case Sport::Volleyball: return translated(QT_TRANSLATE_NOOP("Placar", "SET %1")).arg(number);
    case Sport::Other: return translated(QT_TRANSLATE_NOOP("Placar", "P%1")).arg(number);
    }
    return translated(QT_TRANSLATE_NOOP("Placar", "P%1")).arg(number);
}

} // namespace

QString label(Sport sport, const Period &period)
{
    switch (period.kind) {
    case PeriodKind::Regular: return regularLabel(sport, period.number);
    case PeriodKind::Break: return translated(QT_TRANSLATE_NOOP("Placar", "Intervalo"));
    case PeriodKind::Extra:
        return sport == Sport::Basketball ? numbered(Overtimes, period.number) : numbered(ExtraHalves, period.number);
    case PeriodKind::Shootout: return translated(QT_TRANSLATE_NOOP("Placar", "Pênaltis"));
    case PeriodKind::End: return translated(QT_TRANSLATE_NOOP("Placar", "Fim de jogo"));
    }
    return {};
}

QString shortLabel(Sport sport, const Period &period)
{
    switch (period.kind) {
    case PeriodKind::Regular: return regularShort(sport, period.number);
    case PeriodKind::Break: return translated(QT_TRANSLATE_NOOP("Placar", "INT"));
    case PeriodKind::Extra:
        return sport == Sport::Basketball ? numbered(OvertimesShort, period.number)
                                          : numbered(ExtraHalvesShort, period.number);
    case PeriodKind::Shootout: return translated(QT_TRANSLATE_NOOP("Placar", "PEN"));
    case PeriodKind::End: return translated(QT_TRANSLATE_NOOP("Placar", "FIM"));
    }
    return {};
}

} // namespace fourclip::placar::PeriodTexts
