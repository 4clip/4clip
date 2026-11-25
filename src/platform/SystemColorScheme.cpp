#include "SystemColorScheme.h"

#include <QGuiApplication>
#include <QStyleHints>

namespace fourclip {

namespace {

// Lê e acompanha Qt.styleHints.colorScheme (o mesmo que o QML vê).
class StyleHintsColorScheme final : public SystemColorScheme
{
public:
    StyleHintsColorScheme()
    {
        connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this,
                &SystemColorScheme::changed);
    }

    bool light() const override { return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Light; }

    // Com Unknown o Qt volta a seguir o sistema; com Light/Dark, light() devolve o forçado, mas
    // o ThemePreference só lê light() no "Do sistema", quando nada está forçado.
    void applyToNativeUi(std::optional<bool> light) override
    {
        const Qt::ColorScheme scheme = !light ? Qt::ColorScheme::Unknown
                                       : *light ? Qt::ColorScheme::Light
                                                : Qt::ColorScheme::Dark;
        QGuiApplication::styleHints()->setColorScheme(scheme);
    }
};

} // namespace

std::unique_ptr<SystemColorScheme> makeSystemColorScheme()
{
    return std::make_unique<StyleHintsColorScheme>();
}

} // namespace fourclip
