#include "ThemePreference.h"

#include "SystemColorScheme.h"

#include <QSettings>

namespace fourclip {

namespace {

const QString ThemeKey = QStringLiteral("preferences/theme");

// Gravado por nome, não por número: o arquivo de configurações continua legível.
const QString DarkName = QStringLiteral("dark");
const QString LightName = QStringLiteral("light");
const QString SystemName = QStringLiteral("system");

QString nameOf(ThemePreference::Mode mode)
{
    switch (mode) {
    case ThemePreference::Light:
        return LightName;
    case ThemePreference::System:
        return SystemName;
    case ThemePreference::Dark:
        break;
    }
    return DarkName;
}

// Valor desconhecido ou ausente: escuro, o tema de sempre.
ThemePreference::Mode modeNamed(const QString &name)
{
    if (name == LightName)
        return ThemePreference::Light;
    if (name == SystemName)
        return ThemePreference::System;
    return ThemePreference::Dark;
}

} // namespace

ThemePreference::ThemePreference(QSettings *settings, SystemColorScheme *system, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
    , m_system(system)
{
    Q_ASSERT(settings && system);
    m_mode = modeNamed(m_settings->value(ThemeKey).toString());
    applyToNativeUi();
    m_light = resolveLight();
    connect(m_system, &SystemColorScheme::changed, this, &ThemePreference::refreshLight);
}

void ThemePreference::setMode(Mode mode)
{
    if (mode != Dark && mode != Light && mode != System)
        return;
    if (mode == m_mode)
        return;
    m_mode = mode;
    m_settings->setValue(ThemeKey, nameOf(mode));
    applyToNativeUi();
    emit modeChanged();
    refreshLight();
}

bool ThemePreference::resolveLight() const
{
    if (m_mode == System)
        return m_system && m_system->light();
    return m_mode == Light;
}

// Antes de ler light(): no "Do sistema" o esquema forçado precisa sair primeiro.
void ThemePreference::applyToNativeUi()
{
    m_system->applyToNativeUi(m_mode == System ? std::nullopt : std::optional<bool>(m_mode == Light));
}

void ThemePreference::refreshLight()
{
    const bool light = resolveLight();
    if (light == m_light)
        return;
    m_light = light;
    emit lightChanged();
}

} // namespace fourclip
