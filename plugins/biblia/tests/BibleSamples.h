#pragma once

#include "BiblePackage.h"
#include "PackageReader.h"

#include <QByteArray>
#include <QCryptographicHash>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

// Pacote sintético dos testes (plugins/biblia/tests/data/bible-mini.json, texto de mentira):
// versão "mini" (BT, parcial); Salmos 23 com 6 versículos (o 4 com 200 caracteres, emoji e
// espaços duplos); João 3 com 36 (o 17 vazio); Jó 1 com 3; 4 Macabeus 8 com 27, 28–29 e 30.
namespace take::biblia::samples {

inline QByteArray miniBytes()
{
    QFile file(QStringLiteral(":/bibletest/bible-mini.json"));
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return file.readAll();
}

inline QJsonObject miniJson()
{
    return QJsonDocument::fromJson(miniBytes()).object();
}

inline QByteArray toBytes(const QJsonObject &object)
{
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}

// O pacote mini com outro id de versão (e o mesmo conteúdo).
inline QByteArray miniBytesWithId(const QString &id)
{
    QJsonObject root = miniJson();
    QJsonObject version = root.value(QLatin1String("version")).toObject();
    version.insert(QLatin1String("id"), id);
    root.insert(QLatin1String("version"), version);
    return toBytes(root);
}

inline BiblePackage miniPackage()
{
    return PackageReader::read(miniBytes()).value_or(BiblePackage());
}

inline QByteArray sha256Hex(const QByteArray &bytes)
{
    return QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex();
}

} // namespace take::biblia::samples
