#include "AudioDeviceWatch.h"

namespace fourclip {

QList<AudioDeviceWatch::Change> AudioDeviceWatch::update(const QStringList &used, const QStringList &present)
{
    QSet<QString> missing;
    for (const QString &device : used) {
        if (!device.isEmpty() && !present.contains(device))
            missing.insert(device);
    }

    QList<Change> changes;
    for (const QString &device : used) {
        const bool wasMissing = m_missing.contains(device);
        const bool isMissingNow = missing.contains(device);
        if (wasMissing != isMissingNow)
            changes.append({device, !isMissingNow});
    }
    m_missing = missing;
    return changes;
}

} // namespace fourclip
