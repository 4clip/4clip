#include "DeviceLabels.h"

#include <QCoreApplication>
#include <QHash>
#include <QSet>

namespace fourclip::DeviceLabels {

namespace {

// Q_DECLARE_TR_FUNCTIONS fixa o contexto: o lupdate grava o mesmo que o Text::tr() procura.
struct Text
{
    Q_DECLARE_TR_FUNCTIONS(DeviceLabels)
};

// O primeiro "nome (n)" a partir de `from` que ninguém na lista usa.
QString numbered(const QString &name, int from, const QSet<QString> &taken)
{
    for (int number = from;; ++number) {
        // Os dois de uma vez: um "%2" no nome do aparelho não vira o número.
        const QString label = Text::tr("%1 (%2)").arg(name, QString::number(number));
        if (!taken.contains(label))
            return label;
    }
}

} // namespace

QStringList distinct(const QStringList &names)
{
    QSet<QString> taken(names.cbegin(), names.cend());
    QHash<QString, int> seen;
    QStringList labels;
    labels.reserve(names.size());
    for (const QString &name : names) {
        const int count = ++seen[name];
        const QString label = count == 1 ? name : numbered(name, count, taken);
        taken.insert(label);
        labels.append(label);
    }
    return labels;
}

} // namespace fourclip::DeviceLabels
