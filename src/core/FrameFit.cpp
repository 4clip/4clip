#include "FrameFit.h"

#include "Input.h"

#include <array>
#include <utility>

namespace fourclip::FrameFits {

namespace {

// Os ids vão gravados nos presets.
const std::array<std::pair<FrameFit, QLatin1String>, 4> Ids = {{
    {FrameFit::Fit, QLatin1String("fit")},
    {FrameFit::Fill, QLatin1String("fill")},
    {FrameFit::Stretch, QLatin1String("stretch")},
    {FrameFit::Original, QLatin1String("original")},
}};

} // namespace

QString key()
{
    return QStringLiteral("frameFit");
}

bool appliesTo(InputKind::Value kind)
{
    return kind == InputKind::Camera || kind == InputKind::Screen || kind == InputKind::Video
        || kind == InputKind::Stream;
}

FrameFit of(const Input &input)
{
    return fromId(input.settings.value(key()).toString());
}

QString idOf(FrameFit fit)
{
    for (const auto &[value, id] : Ids) {
        if (value == fit)
            return id;
    }
    return Ids.front().second;
}

FrameFit fromId(const QString &id)
{
    for (const auto &[value, text] : Ids) {
        if (id == text)
            return value;
    }
    return FrameFit::Fit;
}

bool changed(const Input &before, const Input &after)
{
    return appliesTo(after.kind) && of(before) != of(after);
}

QVariantMap sourceSettings(const QVariantMap &settings)
{
    QVariantMap result = settings;
    result.remove(key());
    return result;
}

} // namespace fourclip::FrameFits
