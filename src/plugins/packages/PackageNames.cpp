#include "PackageNames.h"

#include <QRegularExpression>
#include <QStringList>

namespace fourclip::plugin::packages::PackageNames {

namespace {

constexpr int VersionParts = 3;
// Cada parte cabe folgado num int: versões com números maiores são recusadas.
constexpr int MaxVersionPartDigits = 6;

} // namespace

bool isValidId(const QString &id)
{
    static const QRegularExpression pattern(QStringLiteral("^[a-z0-9]+(\\.[a-z0-9-]+)+$"));
    return id.size() <= MaxIdLength && pattern.match(id).hasMatch();
}

bool isValidVersion(const QString &version)
{
    static const QRegularExpression pattern(
        QStringLiteral("^(0|[1-9][0-9]{0,%1})\\.(0|[1-9][0-9]{0,%1})\\.(0|[1-9][0-9]{0,%1})$")
            .arg(MaxVersionPartDigits - 1));
    return pattern.match(version).hasMatch();
}

int compareVersions(const QString &a, const QString &b)
{
    const QStringList left = a.split(QLatin1Char('.'));
    const QStringList right = b.split(QLatin1Char('.'));
    for (int i = 0; i < VersionParts && i < left.size() && i < right.size(); ++i) {
        const int difference = left.at(i).toInt() - right.at(i).toInt();
        if (difference != 0)
            return difference;
    }
    return 0;
}

} // namespace fourclip::plugin::packages::PackageNames
