#include "BibleState.h"

#include "ReferenceFormat.h"

namespace fourclip::biblia::BibleState {

namespace {

QVariant orNull(bool present, const QVariant &value)
{
    return present ? value : QVariant::fromValue(nullptr);
}

QString versionName(const PassageText &text, const QString &versionId)
{
    const auto loaded = text.version(versionId);
    return loaded ? loaded->package.version().name : QString();
}

QVariantList queueOf(const BibleReading &reading, const PassageText &text)
{
    QVariantList queue;
    for (const Passage &passage : reading.queue().items()) {
        const QString reference = ReferenceFormat::withVersion(text.reference(passage), text.abbreviation(passage.version));
        queue.append(QVariantMap{{QStringLiteral("reference"), reference},
                                 {QStringLiteral("current"), passage == reading.passage()}});
    }
    return queue;
}

} // namespace

QVariantMap of(const Source &source, const PassageText &text)
{
    if (source.input == NoInput || !source.reading)
        return {};
    const BibleReading &reading = *source.reading;
    const Passage &passage = reading.passage();
    const bool has = passage.isValid();
    const int index = reading.screenIndex(source.screens);
    return {{QStringLiteral("input"), source.input},
            {QStringLiteral("version"), orNull(has, text.abbreviation(passage.version))},
            {QStringLiteral("versionName"), orNull(has, versionName(text, passage.version))},
            {QStringLiteral("reference"), orNull(has, text.reference(passage))},
            {QStringLiteral("book"), orNull(has, passage.book)},
            {QStringLiteral("chapter"), orNull(has, passage.chapter)},
            {QStringLiteral("start"), orNull(has, passage.start)},
            {QStringLiteral("end"), orNull(has, passage.end)},
            {QStringLiteral("verse"), orNull(has, reading.verse())},
            {QStringLiteral("visible"), has && reading.visible()},
            {QStringLiteral("screen"), index + 1},
            {QStringLiteral("screens"), int(source.screens.size())},
            {QStringLiteral("queue"), queueOf(reading, text)}};
}

} // namespace fourclip::biblia::BibleState
