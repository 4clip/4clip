#include "EventName.h"

#include <QRegularExpression>

namespace take::EventName {

bool isValid(const QString &name)
{
    static const QRegularExpression pattern(QStringLiteral("^[a-z][a-z0-9_]*(\\.[a-z][a-z0-9_]*)+$"));
    return name.size() <= MaxLength && pattern.match(name).hasMatch();
}

} // namespace take::EventName
