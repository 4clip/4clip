#include "JsonValues.h"

#include <QRegularExpression>

namespace fourclip::meuhinario::JsonValues {

int toInt(const QJsonValue &value, int fallback)
{
    if (value.isDouble())
        return value.toInt(fallback);
    if (value.isString()) {
        bool ok = false;
        const int number = value.toString().trimmed().toInt(&ok);
        return ok ? number : fallback;
    }
    return fallback;
}

int toIntInRange(const QJsonValue &value, int min, int max, int fallback)
{
    const int number = toInt(value, fallback);
    return number < min || number > max ? fallback : number;
}

bool toBool(const QJsonValue &value, bool fallback)
{
    if (value.isBool())
        return value.toBool();
    if (value.isDouble())
        return value.toInt() != 0;
    return fallback;
}

QString toText(const QJsonValue &value)
{
    return value.isString() ? value.toString() : QString();
}

QColor toColor(const QJsonValue &value, const QColor &fallback)
{
    static const QRegularExpression HexColor(QStringLiteral("^#[0-9a-fA-F]{6}$"));
    const QString text = value.toString().trimmed();
    return HexColor.match(text).hasMatch() ? QColor(text) : fallback;
}

} // namespace fourclip::meuhinario::JsonValues
