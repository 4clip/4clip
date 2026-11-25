#include "PresetHistory.h"

#include <QSettings>

namespace fourclip {

namespace {

const QString RecentKey = QStringLiteral("presets/recent");
const QString AutoOpenKey = QStringLiteral("presets/autoOpen");
const QString AutosaveKey = QStringLiteral("presets/autosave");

} // namespace

PresetHistory::PresetHistory(QSettings *settings)
    : m_settings(settings)
{
    Q_ASSERT(settings);
}

QStringList PresetHistory::recent() const
{
    return m_settings->value(RecentKey).toStringList();
}

void PresetHistory::touch(const QString &path)
{
    QStringList list = recent();
    list.removeAll(path);
    list.prepend(path);
    m_settings->setValue(RecentKey, list.mid(0, MaxRecent));
}

void PresetHistory::forget(const QString &path)
{
    QStringList list = recent();
    list.removeAll(path);
    m_settings->setValue(RecentKey, list);
    if (autoOpen() == path)
        setAutoOpen({});
}

QString PresetHistory::autoOpen() const
{
    return m_settings->value(AutoOpenKey).toString();
}

void PresetHistory::setAutoOpen(const QString &path)
{
    m_settings->setValue(AutoOpenKey, path);
}

bool PresetHistory::autosave() const
{
    return m_settings->value(AutosaveKey, true).toBool();
}

void PresetHistory::setAutosave(bool on)
{
    m_settings->setValue(AutosaveKey, on);
}

} // namespace fourclip
