#include "BibleBinding.h"

namespace fourclip::biblia {

namespace {

const QString VersionKey = QStringLiteral("v");
const QString StyleKey = QStringLiteral("style");
const QString ReadingKey = QStringLiteral("reading");
const QString FirstPassageKey = QStringLiteral("firstPassage");
const QString QueueAddKey = QStringLiteral("queueAdd");
const QString VerseKey = QStringLiteral("verse");

QList<Passage> passagesOf(const QVariantList &list)
{
    QList<Passage> passages;
    for (const QVariant &item : list) {
        const Passage passage = Passage::fromMap(item.toMap());
        if (passage.isValid())
            passages.append(passage);
    }
    return passages;
}

} // namespace

BibleBinding BibleBinding::fromState(const QVariantMap &state)
{
    BibleBinding binding;
    binding.style = DisplayStyle::fromMap(state.value(StyleKey).toMap());
    binding.reading = state.value(ReadingKey).toMap();
    const QVariantMap first = state.value(FirstPassageKey).toMap();
    binding.firstPassage = Passage::fromMap(first);
    binding.firstVerse = binding.firstPassage.isValid() ? first.value(VerseKey).toInt() : 0;
    binding.queueAdd = passagesOf(state.value(QueueAddKey).toList());
    return binding;
}

QVariantMap BibleBinding::toState(const BibleReading &current) const
{
    return {{VersionKey, FormatVersion}, {StyleKey, style.toMap()}, {ReadingKey, current.toMap()}};
}

} // namespace fourclip::biblia
