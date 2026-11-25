#include "ServiceAnnouncer.h"

#include <QtGlobal>

#if defined(Q_OS_MACOS)
#include "MacServiceAnnouncer.h"
#elif defined(Q_OS_WIN)
#include "WindowsServiceAnnouncer.h"
#elif defined(FOURCLIP_HAS_AVAHI)
#include "AvahiServiceAnnouncer.h"
#endif

namespace fourclip {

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
#if defined(Q_OS_MACOS)
    return std::make_unique<MacServiceAnnouncer>();
#elif defined(Q_OS_WIN)
    return std::make_unique<WindowsServiceAnnouncer>();
#elif defined(FOURCLIP_HAS_AVAHI)
    return std::make_unique<AvahiServiceAnnouncer>();
#else
    return std::make_unique<NullServiceAnnouncer>();
#endif
}

} // namespace fourclip
