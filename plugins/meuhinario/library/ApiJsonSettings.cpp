// Parte de ApiJson: configurações de apresentação e aparência (appearance.ts do Meu Hinário).
#include "ApiJson.h"

#include "JsonValues.h"

#include <algorithm>

namespace fourclip::meuhinario::ApiJson {

using namespace JsonValues;

namespace {

// Faixas aceitas pelo Meu Hinário (PresentationAppearanceRules e V2/PresentationSettingsController).
constexpr int MaxOpacity = 100, MinBoxWidth = 30, MaxBoxWidth = 100, MaxBoxPadding = 150;
constexpr int MaxBorderWidth = 20, MaxBorderRadius = 100;
constexpr int MinFontSize = 24, MaxFontSize = 2000, MinLines = 1, MaxLines = 6;
constexpr int LowerThirdBoxWidth = 92;

// `font_size` da conta não é pixel: é a escala do editor do Meu Hinário, em que 450 (o padrão,
// "100%" na tela de configurações) vale 64 px num quadro de 1920. A saída dele (Presenter.vue)
// converte assim e limita a 24–120 px; o PresentationSetting guarda já em pixels.
constexpr double FontSizePerPixel = 450.0 / 64.0;
constexpr int MinFontPixels = 24, MaxFontPixels = 120;

int pixelsFromFontSize(int fontSize)
{
    return std::clamp(qRound(fontSize / FontSizePerPixel), MinFontPixels, MaxFontPixels);
}

int fontSizeFromPixels(int pixels)
{
    return qRound(pixels * FontSizePerPixel);
}

Appearance::Position positionFromJson(const QJsonValue &value, Appearance::Position fallback)
{
    const QString text = value.toString();
    if (text == QLatin1String("top"))
        return Appearance::Position::Top;
    if (text == QLatin1String("bottom"))
        return Appearance::Position::Bottom;
    return text == QLatin1String("center") ? Appearance::Position::Center : fallback;
}

QString positionToJson(Appearance::Position position)
{
    switch (position) {
    case Appearance::Position::Top: return QStringLiteral("top");
    case Appearance::Position::Bottom: return QStringLiteral("bottom");
    case Appearance::Position::Center: break;
    }
    return QStringLiteral("center");
}

Appearance::Align alignFromJson(const QJsonValue &value, Appearance::Align fallback)
{
    const QString text = value.toString();
    if (text == QLatin1String("left"))
        return Appearance::Align::Left;
    if (text == QLatin1String("right"))
        return Appearance::Align::Right;
    return text == QLatin1String("center") ? Appearance::Align::Center : fallback;
}

QString alignToJson(Appearance::Align align)
{
    switch (align) {
    case Appearance::Align::Left: return QStringLiteral("left");
    case Appearance::Align::Right: return QStringLiteral("right");
    case Appearance::Align::Center: break;
    }
    return QStringLiteral("center");
}

bool isText(const QJsonObject &object, QLatin1String key, QLatin1String expected, bool fallback)
{
    const QJsonValue value = object.value(key);
    return value.isString() ? value.toString() == expected : fallback;
}

void readBackground(const QJsonObject &object, Appearance &appearance)
{
    const auto value = [&object](const char *key) { return object.value(QLatin1String(key)); };
    appearance.backgroundColor = toColor(value("backgroundColor"), appearance.backgroundColor);
    appearance.backgroundImage = isText(object, QLatin1String("backgroundType"), QLatin1String("image"),
        appearance.backgroundImage);
    appearance.backgroundContain = isText(object, QLatin1String("backgroundFit"), QLatin1String("contain"),
        appearance.backgroundContain);
    appearance.backgroundPosition = positionFromJson(value("backgroundPosition"), appearance.backgroundPosition);
}

void readBox(const QJsonObject &object, Appearance &appearance)
{
    const auto value = [&object](const char *key) { return object.value(QLatin1String(key)); };
    appearance.boxEnabled = toBool(value("boxEnabled"), appearance.boxEnabled);
    appearance.boxColor = toColor(value("boxColor"), appearance.boxColor);
    appearance.boxOpacity = toIntInRange(value("boxOpacity"), 0, MaxOpacity, appearance.boxOpacity);
    appearance.boxWidth = toIntInRange(value("boxWidth"), MinBoxWidth, MaxBoxWidth, appearance.boxWidth);
    appearance.boxPadding = toIntInRange(value("boxPadding"), 0, MaxBoxPadding, appearance.boxPadding);
    appearance.boxPosition = positionFromJson(value("boxPosition"), appearance.boxPosition);
}

void readBorderAndText(const QJsonObject &object, Appearance &appearance)
{
    const auto value = [&object](const char *key) { return object.value(QLatin1String(key)); };
    appearance.borderColor = toColor(value("borderColor"), appearance.borderColor);
    appearance.borderWidth = toIntInRange(value("borderWidth"), 0, MaxBorderWidth, appearance.borderWidth);
    appearance.borderRadius = toIntInRange(value("borderRadius"), 0, MaxBorderRadius, appearance.borderRadius);
    appearance.textAlign = alignFromJson(value("textAlign"), appearance.textAlign);
    appearance.textShadow = toBool(value("textShadow"), appearance.textShadow);
}

} // namespace

Appearance defaultAppearance(PresentationSetting::Style style)
{
    Appearance appearance;
    if (style != PresentationSetting::Style::LowerThird)
        return appearance;
    appearance.boxEnabled = true;
    appearance.boxWidth = LowerThirdBoxWidth;
    appearance.boxPosition = Appearance::Position::Bottom;
    appearance.textShadow = true;
    return appearance;
}

Appearance appearanceFromJson(const QJsonObject &object, const Appearance &fallback)
{
    Appearance appearance = fallback;
    readBackground(object, appearance);
    readBox(object, appearance);
    readBorderAndText(object, appearance);
    return appearance;
}

QJsonObject toJson(const Appearance &appearance)
{
    return {
        {QStringLiteral("backgroundColor"), appearance.backgroundColor.name()},
        {QStringLiteral("backgroundFit"), appearance.backgroundContain ? QStringLiteral("contain") : QStringLiteral("cover")},
        {QStringLiteral("backgroundPosition"), positionToJson(appearance.backgroundPosition)},
        {QStringLiteral("backgroundType"), appearance.backgroundImage ? QStringLiteral("image") : QStringLiteral("color")},
        {QStringLiteral("boxEnabled"), appearance.boxEnabled},
        {QStringLiteral("boxColor"), appearance.boxColor.name()},
        {QStringLiteral("boxOpacity"), appearance.boxOpacity},
        {QStringLiteral("boxWidth"), appearance.boxWidth},
        {QStringLiteral("boxPadding"), appearance.boxPadding},
        {QStringLiteral("boxPosition"), positionToJson(appearance.boxPosition)},
        {QStringLiteral("borderColor"), appearance.borderColor.name()},
        {QStringLiteral("borderWidth"), appearance.borderWidth},
        {QStringLiteral("borderRadius"), appearance.borderRadius},
        {QStringLiteral("textAlign"), alignToJson(appearance.textAlign)},
        {QStringLiteral("textShadow"), appearance.textShadow},
    };
}

PresentationSetting settingFromJson(const QJsonObject &object)
{
    const auto value = [&object](const char *key) { return object.value(QLatin1String(key)); };
    PresentationSetting setting;
    setting.id = toInt(value("id"));
    setting.name = toText(value("name"));
    setting.isDefault = toBool(value("default"));
    setting.style = value("theme_font").toString() == QLatin1String("bottom_page")
        ? PresentationSetting::Style::LowerThird : PresentationSetting::Style::Fullscreen;
    setting.lyricColor = toColor(value("lyric_color"), setting.lyricColor);
    setting.chorusColor = toColor(value("chorus_lyric_color"), setting.chorusColor);
    const int fontSize = toIntInRange(value("font_size"), MinFontSize, MaxFontSize, 0);
    if (fontSize > 0)
        setting.fontSize = pixelsFromFontSize(fontSize);
    setting.linesPerSlide = toIntInRange(value("lines_per_slide"), MinLines, MaxLines, setting.linesPerSlide);
    setting.hasAppearance = value("appearance").isObject();
    setting.appearance = appearanceFromJson(value("appearance").toObject(), defaultAppearance(setting.style));
    setting.hasBackgroundImage = toBool(value("has_background_image"));
    setting.updatedAt = dateFromJson(value("updated_at"));
    setting.removed = toBool(value("removed")); // só no cache local
    return setting;
}

QJsonObject toJson(const PresentationSetting &setting)
{
    const bool lowerThird = setting.style == PresentationSetting::Style::LowerThird;
    return {
        {QStringLiteral("id"), setting.id},
        {QStringLiteral("name"), setting.name},
        {QStringLiteral("default"), setting.isDefault},
        {QStringLiteral("theme_font"), lowerThird ? QStringLiteral("bottom_page") : QStringLiteral("full_page")},
        {QStringLiteral("lyric_color"), setting.lyricColor.name()},
        {QStringLiteral("chorus_lyric_color"), setting.chorusColor.name()},
        {QStringLiteral("font_size"), fontSizeFromPixels(setting.fontSize)},
        {QStringLiteral("lines_per_slide"), setting.linesPerSlide},
        {QStringLiteral("appearance"), setting.hasAppearance ? QJsonValue(toJson(setting.appearance)) : QJsonValue()},
        {QStringLiteral("has_background_image"), setting.hasBackgroundImage},
        {QStringLiteral("updated_at"), dateToJson(setting.updatedAt)},
        {QStringLiteral("removed"), setting.removed},
    };
}

} // namespace fourclip::meuhinario::ApiJson
