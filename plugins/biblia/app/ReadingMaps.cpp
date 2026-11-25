#include "ReadingMaps.h"

namespace fourclip::biblia::ReadingMaps {

QVariantMap current(const ReadingView &view, const BibleReading &reading, const DisplayStyle &style)
{
    const Passage &passage = reading.passage();
    if (!passage.isValid())
        return {};
    const PassageText &text = view.text();
    const QList<BibleScreen> screens = view.screensFor(style, reading);
    return {{QStringLiteral("reference"), text.reference(passage)},
            {QStringLiteral("abbreviation"), text.abbreviation(passage.version)},
            {QStringLiteral("visible"), reading.visible()},
            {QStringLiteral("screen"), reading.screenIndex(screens) + 1},
            {QStringLiteral("screens"), int(screens.size())},
            {QStringLiteral("available"), text.version(passage.version) != nullptr}};
}

QVariantMap inputView(const ReadingView &view, const BibleReading &reading, const DisplayStyle &style)
{
    const Passage &passage = reading.passage();
    const PassageText &text = view.text();
    const QList<BibleScreen> screens = view.screensFor(style, reading);
    const bool has = passage.isValid();
    return {{QStringLiteral("style"), style.toMap()},
            {QStringLiteral("reference"), has ? text.reference(passage) : QString()},
            {QStringLiteral("abbreviation"), has ? text.abbreviation(passage.version) : QString()},
            {QStringLiteral("version"), passage.version},
            {QStringLiteral("visible"), reading.visible()},
            {QStringLiteral("available"), text.version(passage.version) != nullptr},
            {QStringLiteral("screen"), reading.screenIndex(screens) + 1},
            {QStringLiteral("screens"), int(screens.size())}};
}

} // namespace fourclip::biblia::ReadingMaps
