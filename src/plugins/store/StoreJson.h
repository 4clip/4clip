#pragma once

#include "StoreResult.h"
#include "StoreTypes.h"

#include <QByteArray>
#include <QJsonObject>
#include <QJsonValue>

// Leitura tolerante dos campos comuns aos JSONs da loja. Campos desconhecidos são ignorados
// (a loja pode acrescentar campos sem quebrar 4clips antigos); campos obrigatórios inválidos
// invalidam só o item em que estão.
namespace fourclip::store::json {

StoreResult<QJsonObject> parseObject(const QByteArray &bytes);
QString invalidDataMessage();

bool isPluginId(const QString &id);
bool isVersion(const QString &version);
bool isSha256(const QString &hex);

QStringList stringList(const QJsonValue &value);
QDateTime dateTime(const QJsonValue &value);
StorePublisher publisher(const QJsonValue &value);
std::optional<StoreRelease> release(const QJsonValue &value);

} // namespace fourclip::store::json
