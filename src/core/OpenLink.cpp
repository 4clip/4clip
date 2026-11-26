#include "OpenLink.h"

#include <QUrl>
#include <QUrlQuery>

#include <algorithm>

namespace fourclip {

namespace {

bool isUnsafe(QChar character)
{
    return !character.isPrint() || character == QChar::ReplacementCharacter;
}

QString presetValue(const QUrl &url)
{
    QString encoded = QUrlQuery(url).queryItemValue(QStringLiteral("preset"), QUrl::FullyEncoded);
    // Formulários HTML escrevem espaço como "+"; um "+" de verdade chega como %2B.
    encoded.replace(QLatin1Char('+'), QLatin1String("%20"));
    return QUrl::fromPercentEncoding(encoded.toUtf8());
}

} // namespace

OpenLink OpenLink::parse(const QUrl &url)
{
    OpenLink link;
    const bool fourclipScheme = url.scheme().compare(QLatin1String("fourclip"), Qt::CaseInsensitive) == 0;
    const bool openCommand = url.host().compare(QLatin1String("open"), Qt::CaseInsensitive) == 0;
    const bool showCommand = url.host().compare(QLatin1String("show"), Qt::CaseInsensitive) == 0;
    if (!url.isValid() || !fourclipScheme || !(openCommand || showCommand) || url.toEncoded().size() > MaxUrlLength)
        return link;
    link.recognized = true;
    link.showOnly = showCommand;
    if (openCommand)
        link.preset = cleanPresetName(presetValue(url));
    return link;
}

QString OpenLink::cleanPresetName(const QString &name)
{
    const QString trimmed = name.trimmed();
    if (trimmed.size() > MaxPresetNameLength || std::any_of(trimmed.cbegin(), trimmed.cend(), isUnsafe))
        return {};
    return trimmed;
}

} // namespace fourclip
