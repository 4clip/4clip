#include "SignInLink.h"

#include <QUrl>
#include <QUrlQuery>

#include <algorithm>

namespace fourclip {

namespace {

bool isHexDigit(QChar character)
{
    return (character >= QLatin1Char('0') && character <= QLatin1Char('9'))
           || (character >= QLatin1Char('a') && character <= QLatin1Char('f'));
}

bool isWellFormedCode(const QString &code)
{
    return code.size() >= SignInLink::MinCodeLength && code.size() <= SignInLink::MaxCodeLength
           && std::all_of(code.cbegin(), code.cend(), isHexDigit);
}

} // namespace

SignInLink SignInLink::parse(const QUrl &url)
{
    SignInLink link;
    const bool fourclipScheme = url.scheme().compare(QLatin1String("fourclip"), Qt::CaseInsensitive) == 0;
    const bool signInCommand = url.host().compare(QLatin1String("signin"), Qt::CaseInsensitive) == 0;
    if (!url.isValid() || !fourclipScheme || !signInCommand)
        return link;
    link.recognized = true;
    const QString code = QUrlQuery(url).queryItemValue(QStringLiteral("code")).toLower();
    if (isWellFormedCode(code))
        link.code = code;
    return link;
}

} // namespace fourclip
