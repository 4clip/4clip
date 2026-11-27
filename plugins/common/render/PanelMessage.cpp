#include "PanelMessage.h"

namespace fourclip::plugincommon::PanelMessage {

namespace {

QString hex(const QColor &color)
{
    return color.name(QColor::HexRgb);
}

QString position(Appearance::Position value)
{
    switch (value) {
    case Appearance::Position::Top: return QStringLiteral("top");
    case Appearance::Position::Bottom: return QStringLiteral("bottom");
    case Appearance::Position::Center: break;
    }
    return QStringLiteral("center");
}

QString align(Appearance::Align value)
{
    switch (value) {
    case Appearance::Align::Left: return QStringLiteral("left");
    case Appearance::Align::Right: return QStringLiteral("right");
    case Appearance::Align::Center: break;
    }
    return QStringLiteral("center");
}

// Os nomes de `appearance` em resources/js/lib/appearance.ts do Meu Hinário.
QJsonObject appearanceOf(const Appearance &appearance)
{
    return {
        {QStringLiteral("backgroundFit"), appearance.backgroundContain ? QStringLiteral("contain") : QStringLiteral("cover")},
        {QStringLiteral("backgroundPosition"), position(appearance.backgroundPosition)},
        {QStringLiteral("boxEnabled"), appearance.boxEnabled},
        {QStringLiteral("boxColor"), hex(appearance.boxColor)},
        {QStringLiteral("boxOpacity"), appearance.boxOpacity},
        {QStringLiteral("boxWidth"), appearance.boxWidth},
        {QStringLiteral("boxPadding"), appearance.boxPadding},
        {QStringLiteral("boxPosition"), position(appearance.boxPosition)},
        {QStringLiteral("borderColor"), hex(appearance.borderColor)},
        {QStringLiteral("borderWidth"), appearance.borderWidth},
        {QStringLiteral("borderRadius"), appearance.borderRadius},
        {QStringLiteral("textAlign"), align(appearance.textAlign)},
        {QStringLiteral("textShadow"), appearance.textShadow},
    };
}

// A mesma regra do BackgroundPainter: sem `appearance`, a imagem da configuração vale; com ela,
// só se o tipo de fundo é imagem.
bool usesImage(const PresentationSetting &setting)
{
    const bool chosen = !setting.hasAppearance || setting.appearance.backgroundImage;
    return chosen && setting.hasBackgroundImage && !setting.backgroundImageFile.isEmpty();
}

} // namespace

QJsonObject state(const PresentationSetting &setting, const Slide &slide, const RenderOptions &options,
                  const QString &backgroundPath)
{
    const bool hidden = options.hidden || slide.end;
    const bool lowerThird = setting.style == PresentationSetting::Style::LowerThird;
    const QColor background = setting.hasAppearance ? setting.appearance.backgroundColor : Appearance().backgroundColor;
    QJsonObject message{
        {QStringLiteral("type"), QStringLiteral("state")},
        {QStringLiteral("text"), hidden ? QString() : slide.text},
        {QStringLiteral("reference"), hidden ? QString() : options.reference},
        {QStringLiteral("hidden"), hidden},
        {QStringLiteral("style"), lowerThird ? QStringLiteral("lower-third") : QStringLiteral("full")},
        {QStringLiteral("background"), options.transparentBackground ? QStringLiteral("transparent") : hex(background)},
        {QStringLiteral("backgroundImage"), usesImage(setting) ? backgroundPath : QString()},
        {QStringLiteral("color"), hex(slide.chorus ? setting.chorusColor : setting.lyricColor)},
        {QStringLiteral("fontSize"), setting.fontSize},
    };
    if (setting.hasAppearance)
        message.insert(QStringLiteral("appearance"), appearanceOf(setting.appearance));
    return message;
}

} // namespace fourclip::plugincommon::PanelMessage
