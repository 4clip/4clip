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
namespace fourclip::biblia::samples {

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

inline BiblePackage miniPackage()
{
    return PackageReader::read(miniBytes()).value_or(BiblePackage());
}

inline QByteArray sha256Hex(const QByteArray &bytes)
{
    return QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex();
}

} // namespace fourclip::biblia::samples
