#include "AssistantSettingsController.h"

#include <QSettings>

namespace fourclip {

AssistantSettingsController::AssistantSettingsController(QSettings *settings, SecretStore *secrets, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
    , m_key(secrets)
    , m_enabled(settings->value(EnabledKey, false).toBool())
    , m_masked(m_key.masked())
{
}

void AssistantSettingsController::setEnabled(bool enabled)
{
    if (m_enabled == enabled)
        return;
    m_enabled = enabled;
    m_settings->setValue(EnabledKey, enabled);
    emit enabledChanged();
}

bool AssistantSettingsController::saveKey(const QString &key)
{
    const bool saved = m_key.save(key);
    refreshKey();
    return saved;
}

void AssistantSettingsController::clearKey()
{
    m_key.clear();
    refreshKey();
}

void AssistantSettingsController::refreshKey()
{
    const QString masked = m_key.masked();
    if (masked == m_masked)
        return;
    m_masked = masked;
    emit keyChanged();
}

} // namespace fourclip
