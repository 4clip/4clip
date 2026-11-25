#include "MatchPeriods.h"

namespace fourclip::placar::MatchPeriods {

namespace {

bool isValid(const QList<Period> &periods, int index)
{
    return index >= 0 && index < periods.size();
}

// Próximo índice no sentido `step` (+1 ou -1) que não é opcional; -1 se não há.
int nextRegular(const QList<Period> &periods, int index, int step)
{
    for (int candidate = index + step; isValid(periods, candidate); candidate += step) {
        if (!periods.at(candidate).isOptional())
            return candidate;
    }
    return -1;
}

} // namespace

int next(const QList<Period> &periods, int index)
{
    if (!isValid(periods, index) || periods.at(index).kind == PeriodKind::End)
        return -1;
    if (periods.at(index).isOptional())
        return isValid(periods, index + 1) ? index + 1 : -1;
    return nextRegular(periods, index, 1);
}

int previous(const QList<Period> &periods, int index)
{
    if (!isValid(periods, index) || index == 0)
        return -1;
    if (periods.at(index).isOptional())
        return index - 1;
    return nextRegular(periods, index, -1);
}

int endIndex(const QList<Period> &periods)
{
    return periods.isEmpty() ? 0 : int(periods.size() - 1);
}

} // namespace fourclip::placar::MatchPeriods
