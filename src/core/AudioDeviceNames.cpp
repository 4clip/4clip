#include "AudioDeviceNames.h"

#include <QStringList>

#include <algorithm>

namespace fourclip::AudioDeviceNames {

bool looksBuiltIn(const QString &name)
{
    static const QStringList marks{QStringLiteral("macbook"),  QStringLiteral("imac"),
                                   QStringLiteral("mac mini"), QStringLiteral("mac studio"),
                                   QStringLiteral("built-in"), QStringLiteral("embutido"),
                                   QStringLiteral("interno"),  QStringLiteral("internal"),
                                   QStringLiteral("realtek")};
    const QString lower = name.toLower();
    return std::any_of(marks.cbegin(), marks.cend(), [&](const QString &mark) { return lower.contains(mark); });
}

} // namespace fourclip::AudioDeviceNames
