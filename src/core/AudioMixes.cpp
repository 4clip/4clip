#include "AudioMixes.h"

#include <algorithm>
#include <cmath>

namespace fourclip {

namespace AudioMixes {

QString letter(int mix)
{
    if (mix == Master)
        return QStringLiteral("M");
    if (!isBus(mix))
        return {};
    return QString(QChar(u'A' + (mix - FirstBus)));
}

int fromLetter(const QString &text)
{
    const QString wanted = text.trimmed().toUpper();
    if (wanted == QLatin1String("MASTER"))
        return Master;
    for (int mix = Master; mix < Count; ++mix) {
        if (wanted == letter(mix))
            return mix;
    }
    return -1;
}

QStringList letters(Mask mask)
{
    QStringList result;
    for (int mix = Master; mix < Count; ++mix) {
        if (mask & bit(mix))
            result.append(letter(mix));
    }
    return result;
}

Mask fromLetters(const QStringList &letters)
{
    Mask mask = 0;
    for (const QString &each : letters) {
        const int mix = fromLetter(each);
        if (isValid(mix))
            mask |= bit(mix);
    }
    return mask;
}

} // namespace AudioMixes

namespace AudioVolume {

namespace {

constexpr double DbPerDecade = 20.0;

} // namespace

double dbFromPercent(double percent)
{
    if (!std::isfinite(percent) || percent <= 0.0)
        return MinDb;
    const double db = DbPerDecade * std::log10(std::min(percent, MaxPercent) / MaxPercent);
    return std::max(db, MinDb);
}

int percentFromDb(double db)
{
    if (!std::isfinite(db) || db <= MinDb)
        return 0;
    const double percent = MaxPercent * std::pow(10.0, std::min(db, 0.0) / DbPerDecade);
    return int(std::lround(percent));
}

double meterStep(double db)
{
    constexpr double StepsPerDb = 2.0;
    if (!std::isfinite(db) || db <= MinDb)
        return MinDb;
    return std::round(db * StepsPerDb) / StepsPerDb;
}

} // namespace AudioVolume

} // namespace fourclip
