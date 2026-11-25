#pragma once

#include <QObject>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

class QSettings;

namespace fourclip {

class SystemColorScheme;

// Configurações › Geral › Tema: Escuro, Claro ou Do sistema, por computador. `light` diz qual
// paleta o Theme do QML usa agora; em "Do sistema" ele acompanha o macOS ao vivo.
class ThemePreference : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    Q_PROPERTY(fourclip::ThemePreference::Mode mode READ mode WRITE setMode NOTIFY modeChanged)
    Q_PROPERTY(bool light READ light NOTIFY lightChanged)

public:
    enum Mode { Dark, Light, System };
    Q_ENUM(Mode)

    ThemePreference(QSettings *settings, SystemColorScheme *system, QObject *parent = nullptr);

    Mode mode() const { return m_mode; }
    void setMode(Mode mode);
    bool light() const { return m_light; }

signals:
    void modeChanged();
    void lightChanged();

private:
    bool resolveLight() const;
    void refreshLight();
    void applyToNativeUi();

    QPointer<QSettings> m_settings;
    QPointer<SystemColorScheme> m_system;
    Mode m_mode = Dark;
    bool m_light = false;
};

} // namespace fourclip
