#pragma once

#include <QVariant>

// Leitura tolerante de valores de um QVariantMap (estado do preset, que pode ter sido editado à
// mão): número fora dos limites ou que não é número volta ao padrão, sem derrubar nada.
namespace fourclip::placar::MapValues {

inline int intIn(const QVariant &value, int min, int max, int fallback)
{
    bool ok = false;
    const int number = value.toInt(&ok);
    return ok && number >= min && number <= max ? number : fallback;
}

inline qint64 nonNegative(const QVariant &value, qint64 fallback)
{
    bool ok = false;
    const qint64 number = value.toLongLong(&ok);
    return ok && number >= 0 ? number : fallback;
}

} // namespace fourclip::placar::MapValues
