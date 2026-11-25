#include "NdiSourceName.h"

#include <QRegularExpression>

namespace fourclip {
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

bool isFourclipOutput(const QString &name, const QString &localMachine)
{
    static const QRegularExpression fourclipSender(QStringLiteral("^4clip \\d+$"));
    // O NDI do macOS anuncia "MÁQUINA.LOCAL (fonte)": conta só o primeiro rótulo.
    const QString host = machine(name).section(QLatin1Char('.'), 0, 0);
    return !localMachine.isEmpty() && host.compare(localMachine, Qt::CaseInsensitive) == 0
           && fourclipSender.match(source(name)).hasMatch();
}

} // namespace NdiSourceName
} // namespace fourclip
