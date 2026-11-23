#include "ReadingMaps.h"

namespace take::biblia::ReadingMaps {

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
            {QStringLiteral("screens"), int(screens.size())},
            {QStringLiteral("verses"), verses(view, reading)}};
}

QVariantList verses(const ReadingView &view, const BibleReading &reading)
{
    QVariantList list;
    for (const Verse &verse : view.text().verses(reading.passage())) {
        list.append(QVariantMap{{QStringLiteral("number"), verse.number},
                                {QStringLiteral("label"), verse.label()},
                                {QStringLiteral("preview"), verse.text},
                                {QStringLiteral("blank"), verse.isBlank()},
                                {QStringLiteral("current"), verse.contains(reading.verse())}});
    }
    return list;
}

} // namespace take::biblia::ReadingMaps
