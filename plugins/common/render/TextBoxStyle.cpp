#include "TextBoxStyle.h"

#include <algorithm>

namespace fourclip::plugincommon {

namespace {

constexpr qreal ReferenceWidth = 1920.0;
// Porcentagens do CSS (padding e margin em % são da largura do palco).
constexpr qreal FullscreenWidth = 0.90;
constexpr qreal FullscreenPadding = 0.04;
constexpr qreal FullscreenMaxHeight = 0.85;
constexpr qreal LowerThirdWidth = 0.92;
constexpr qreal LowerThirdPaddingX = 0.04;
constexpr qreal LowerThirdPaddingY = 0.015;
constexpr qreal LowerThirdMargin = 0.04;
constexpr qreal LowerThirdMaxHeight = 0.40;
constexpr qreal LowerThirdRadius = 8;
constexpr int LowerThirdBoxAlpha = 0xb0;
constexpr qreal AppearanceMargin = 0.04;

TextBoxStyle fullscreen(const QSize &frame)
{
    TextBoxStyle style;
    style.width = frame.width() * FullscreenWidth;
    style.paddingX = style.paddingY = frame.width() * FullscreenPadding;
    style.maxContentHeight = frame.height() * FullscreenMaxHeight;
    return style;
}

TextBoxStyle lowerThird(const QSize &frame)
{
    TextBoxStyle style;
    style.width = frame.width() * LowerThirdWidth;
    style.paddingX = frame.width() * LowerThirdPaddingX;
    style.paddingY = frame.width() * LowerThirdPaddingY;
    style.marginBottom = frame.width() * LowerThirdMargin;
    style.radius = LowerThirdRadius * frame.width() / ReferenceWidth;
    style.boxColor = QColor(0, 0, 0, LowerThirdBoxAlpha);
    style.textShadow = true;
    style.anchor = TextBoxStyle::Anchor::Bottom;
    style.maxContentHeight = frame.height() * LowerThirdMaxHeight;
    return style;
}

TextBoxStyle::Anchor anchorFor(Appearance::Position position)
{
    switch (position) {
    case Appearance::Position::Top: return TextBoxStyle::Anchor::Top;
    case Appearance::Position::Bottom: return TextBoxStyle::Anchor::Bottom;
    case Appearance::Position::Center: break;
    }
    return TextBoxStyle::Anchor::Center;
}

QColor boxColor(const Appearance &appearance)
{
    if (!appearance.boxEnabled)
        return Qt::transparent;
    QColor color = appearance.boxColor;
    color.setAlphaF(std::clamp(appearance.boxOpacity, 0, 100) / 100.0);
    return color;
}

// Mesmo efeito do bloco `if (message.appearance ...)` do panel.html.
void applyAppearance(TextBoxStyle &style, const Appearance &appearance, const QSize &frame)
{
    const qreal scale = frame.width() / ReferenceWidth;
    style.anchor = anchorFor(appearance.boxPosition);
    style.marginTop = style.marginBottom = frame.width() * AppearanceMargin;
    style.width = frame.width() * std::clamp(appearance.boxWidth, 30, 100) / 100.0;
    style.paddingX = style.paddingY = std::clamp(appearance.boxPadding, 0, 150) * scale;
    style.boxColor = boxColor(appearance);
    style.borderWidth = std::clamp(appearance.borderWidth, 0, 20) * scale;
    style.borderColor = appearance.borderColor;
    style.radius = std::clamp(appearance.borderRadius, 0, 100) * scale;
    style.textAlign = appearance.textAlign;
    style.textShadow = appearance.textShadow;
}

} // namespace

TextBoxStyle TextBoxStyle::from(const PresentationSetting &setting, const QSize &frame)
{
    const bool isLowerThird = setting.style == PresentationSetting::Style::LowerThird;
    TextBoxStyle style = isLowerThird ? lowerThird(frame) : fullscreen(frame);
    if (setting.hasAppearance)
        applyAppearance(style, setting.appearance, frame);
    return style;
}

} // namespace fourclip::plugincommon
