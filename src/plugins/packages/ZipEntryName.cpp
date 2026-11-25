#include "ZipEntryName.h"

#include <QStringList>

namespace fourclip::plugin::packages::ZipEntryName {

namespace {

bool hasForbiddenCharacter(const QString &name)
{
    for (const QChar c : name) {
        if (c.unicode() < 0x20 || c == QLatin1Char('\\') || c == QLatin1Char(':'))
            return true;
    }
    return false;
}

bool hasUnsafeSegment(const QString &name)
{
    QString path = name;
    if (path.endsWith(QLatin1Char('/')))
        path.chop(1);
    const QStringList segments = path.split(QLatin1Char('/'));
    for (const QString &segment : segments) {
        if (segment.isEmpty() || segment == QLatin1String(".") || segment == QLatin1String(".."))
            return true;
    }
    return false;
}

} // namespace

bool isSafe(const QString &name)
{
    if (name.isEmpty() || name == QLatin1String("/") || name.startsWith(QLatin1Char('/')))
        return false;
    return !hasForbiddenCharacter(name) && !hasUnsafeSegment(name);
}

QString collisionKey(const QString &name)
{
    QString key = name.normalized(QString::NormalizationForm_C).toCaseFolded();
    if (key.endsWith(QLatin1Char('/')))
        key.chop(1);
    return key;
}

} // namespace fourclip::plugin::packages::ZipEntryName
