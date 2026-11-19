#include "ServiceAnnouncer.h"

#include <QtGlobal>

#ifdef Q_OS_MACOS
#include "MacServiceAnnouncer.h"
#endif

namespace take {

namespace {

constexpr qsizetype MaxTxtEntryBytes = 255;

} // namespace

QByteArray ServiceAnnouncement::txtRecord() const
{
    QByteArray record;
    for (const auto &[key, value] : txt) {
        const QByteArray entry = (key + '=' + value).left(MaxTxtEntryBytes);
        record.append(char(entry.size()));
        record.append(entry);
    }
    if (record.isEmpty())
        record.append('\0');
    return record;
}

std::unique_ptr<ServiceAnnouncer> makeSystemServiceAnnouncer()
{
#ifdef Q_OS_MACOS
    return std::make_unique<MacServiceAnnouncer>();
#else
    return std::make_unique<NullServiceAnnouncer>();
#endif
}

} // namespace take
