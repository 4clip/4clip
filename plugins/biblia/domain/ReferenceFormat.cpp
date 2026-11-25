#include "ReferenceFormat.h"

namespace fourclip::biblia::ReferenceFormat {

namespace {

// "23", "23:1" ou "23:1–3".
QString rangeOf(int chapter, int start, int end)
{
    if (start <= 0)
        return QString::number(chapter);
    if (end <= start)
        return QStringLiteral("%1:%2").arg(QString::number(chapter), QString::number(start));
    return QStringLiteral("%1:%2–%3").arg(QString::number(chapter), QString::number(start), QString::number(end));
}

} // namespace

QString full(const QString &bookName, int chapter, int start, int end)
{
    return QStringLiteral("%1 %2").arg(bookName, rangeOf(chapter, start, end));
}

QString withVersion(const QString &reference, const QString &abbreviation)
{
    if (abbreviation.isEmpty())
        return reference;
    return QStringLiteral("%1 · %2").arg(reference, abbreviation);
}

QString compact(const QString &abbreviation, int chapter, int start, int end)
{
    return full(abbreviation, chapter, start, end);
}

} // namespace fourclip::biblia::ReferenceFormat
