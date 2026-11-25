#pragma once

#include <QColor>
#include <QJsonValue>
#include <QString>

// Leitura tolerante de valores JSON (número como texto, null, fora de faixa). Uso interno
// das conversões de ApiJson.
namespace fourclip::meuhinario::JsonValues {

int toInt(const QJsonValue &value, int fallback = 0);
int toIntInRange(const QJsonValue &value, int min, int max, int fallback);
bool toBool(const QJsonValue &value, bool fallback = false);
QString toText(const QJsonValue &value);
// Só aceita "#rrggbb"; qualquer outra coisa devolve o padrão.
QColor toColor(const QJsonValue &value, const QColor &fallback);

} // namespace fourclip::meuhinario::JsonValues
