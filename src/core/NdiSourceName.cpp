#include "NdiSourceName.h"

#include <QRegularExpression>
#include <QSysInfo>

namespace take {
namespace NdiSourceName {

namespace {

const QString Opening = QStringLiteral(" (");

// Posição do " (" que abre o nome da fonte, ou -1 se o nome não tem a forma "MÁQUINA (fonte)".
qsizetype openingOf(const QString &name)
{
    if (!name.endsWith(QLatin1Char(')')))
        return -1;
    return name.indexOf(Opening);
}

} // namespace

QString machine(const QString &name)
{
    const qsizetype opening = openingOf(name);
    return opening < 0 ? name : name.left(opening);
}

QString source(const QString &name)
{
    const qsizetype opening = openingOf(name);
    if (opening < 0)
        return {};
    const qsizetype start = opening + Opening.size();
    return name.mid(start, name.size() - start - 1);
}

QString localMachine()
{
    return QSysInfo::machineHostName().section(QLatin1Char('.'), 0, 0).toUpper();
}

bool isTakeOutput(const QString &name, const QString &localMachine)
{
    static const QRegularExpression takeSender(QStringLiteral("^Take \\d+$"));
    return !localMachine.isEmpty() && machine(name).compare(localMachine, Qt::CaseInsensitive) == 0
           && takeSender.match(source(name)).hasMatch();
}

} // namespace NdiSourceName
} // namespace take
