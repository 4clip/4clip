#include "Passage.h"

namespace fourclip::biblia {

namespace {

const QString VersionKey = QStringLiteral("version");
const QString BookKey = QStringLiteral("book");
const QString ChapterKey = QStringLiteral("chapter");
const QString StartKey = QStringLiteral("start");
const QString EndKey = QStringLiteral("end");

} // namespace

bool Passage::isValid() const
{
    return !version.isEmpty() && !book.isEmpty() && chapter > 0 && start > 0 && end >= start;
}

QVariantMap Passage::toMap() const
{
    return {
        {VersionKey, version},
        {BookKey, book},
        {ChapterKey, chapter},
        {StartKey, start},
        {EndKey, end},
    };
}

Passage Passage::fromMap(const QVariantMap &map)
{
    Passage passage;
    passage.version = map.value(VersionKey).toString();
    passage.book = map.value(BookKey).toString();
    passage.chapter = map.value(ChapterKey).toInt();
    passage.start = map.value(StartKey).toInt();
    passage.end = map.value(EndKey).toInt();
    return passage;
}

} // namespace fourclip::biblia
