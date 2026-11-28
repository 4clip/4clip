#include "SlideFiles.h"

#include <QFileInfo>

#include <algorithm>

namespace fourclip {
namespace SlideFiles {

namespace {

bool hasSuffix(const QString &file, const QString &suffix)
{
    return QFileInfo(file).suffix().compare(suffix, Qt::CaseInsensitive) == 0;
}

} // namespace

const QStringList &presentationSuffixes()
{
    static const QStringList suffixes {
        QStringLiteral("pptx"), QStringLiteral("ppt"), QStringLiteral("key"), QStringLiteral("odp")};
    return suffixes;
}

QString filePatterns()
{
    QStringList patterns {QStringLiteral("*.pdf")};
    for (const QString &suffix : presentationSuffixes())
        patterns.append(QStringLiteral("*.") + suffix);
    return patterns.join(QLatin1Char(' '));
}

bool isPdf(const QString &file)
{
    return hasSuffix(file, QStringLiteral("pdf"));
}

bool isPresentation(const QString &file)
{
    return std::any_of(presentationSuffixes().cbegin(), presentationSuffixes().cend(),
        [&file](const QString &suffix) { return hasSuffix(file, suffix); });
}

bool accepts(const QString &file)
{
    return isPdf(file) || isPresentation(file);
}

} // namespace SlideFiles
} // namespace fourclip
