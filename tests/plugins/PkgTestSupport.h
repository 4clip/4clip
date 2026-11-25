#pragma once

// Apoio aos testes dos pacotes .4clipplugin (tst_pkg_*): manifesto de exemplo, montagem de
// pacotes com ou sem assinatura e remendos em bytes de zip para simular pacotes hostis.

#include "Ed25519Signer.h"
#include "Ed25519Verifier.h"
#include "PackageBuilder.h"
#include "PluginPlatform.h"
#include "PluginTypes.h"
#include "TrustedKeys.h"

#include <QByteArray>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QString>
#include <QtEndian>

#include <optional>

namespace pkgtest {

using namespace fourclip::plugin::packages;

// Nome de executável na plataforma atual: no Windows só um .exe roda (QFileInfo::isExecutable).
inline QString executableName(const QString &base)
{
#ifdef Q_OS_WIN
    return base + QStringLiteral(".exe");
#else
    return base;
#endif
}

inline QString executablePath()
{
    return QStringLiteral("bin/%1/%2").arg(PluginPlatform::current(), executableName(QStringLiteral("plugin")));
}

// Uma plataforma que não é a desta máquina (pacote sem versão para ela).
inline QString otherPlatform()
{
    return PluginPlatform::current() == QLatin1String("windows-x64") ? QStringLiteral("linux-arm64")
                                                                   : QStringLiteral("windows-x64");
}

inline QJsonObject manifestObject(const QString &version = QStringLiteral("1.0.0"))
{
    return QJsonObject {
        {QStringLiteral("id"), QStringLiteral("io.fourclip.teste")},
        {QStringLiteral("name"), QStringLiteral("Teste")},
        {QStringLiteral("version"), version},
        {QStringLiteral("vendor"), QStringLiteral("4clip")},
        {QStringLiteral("description"), QStringLiteral("Plugin de teste")},
        {QStringLiteral("apiMin"), fourclip::plugin::ApiVersion},
        {QStringLiteral("apiMax"), fourclip::plugin::ApiVersion},
        {QStringLiteral("platforms"), QJsonObject {{PluginPlatform::current(), executablePath()}}},
    };
}

inline QByteArray toJson(const QJsonObject &object)
{
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}

// Um signatário com o id da chave; o par é gerado na hora pela OpenSSL.
struct TestKey
{
    QString id;
    Ed25519KeyPair pair;

    static TestKey generate(const QString &id) { return {id, Ed25519KeyPair::generate().value()}; }
    Ed25519Signer signer() const { return Ed25519Signer(pair.privateKey); }
    QByteArray publicBase64() const { return pair.publicKey.toBase64(); }
};

inline Ed25519Verifier verifierFor(const QList<TestKey> &keys)
{
    TrustedKeys trusted;
    for (const TestKey &key : keys)
        trusted.add(key.id, key.publicBase64());
    return Ed25519Verifier(trusted);
}

struct PackageSpec
{
    QJsonObject manifest = manifestObject();
    QMap<QString, QByteArray> extraFiles;
    std::optional<TestKey> key;
    QByteArray executable = QByteArrayLiteral("#!/bin/sh\nexit 0\n");
};

inline QByteArray buildPackage(const PackageSpec &spec)
{
    PackageBuilder builder;
    builder.addFile(QStringLiteral("plugin.json"), toJson(spec.manifest));
    builder.addFile(executablePath(), spec.executable);
    for (auto it = spec.extraFiles.constBegin(); it != spec.extraFiles.constEnd(); ++it)
        builder.addFile(it.key(), it.value());
    if (spec.key)
        builder.setSigner(spec.key->signer(), spec.key->id);
    return builder.build().package;
}

inline bool writeFile(const QString &path, const QByteArray &data)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly | QIODevice::Truncate) && file.write(data) == data.size();
}

inline QByteArray readFile(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

// Posição do cabeçalho (local "PK\3\4" ou central "PK\1\2") da entrada `name` no zip.
inline qsizetype headerOf(const QByteArray &zip, const QByteArray &signature, const QByteArray &name)
{
    const int nameOffset = signature == QByteArrayLiteral("PK\x01\x02") ? 46 : 30;
    for (qsizetype at = zip.indexOf(signature); at >= 0; at = zip.indexOf(signature, at + 1)) {
        if (zip.mid(at + nameOffset, name.size()) == name)
            return at;
    }
    return -1;
}

inline qsizetype centralHeaderOf(const QByteArray &zip, const QByteArray &name)
{
    return headerOf(zip, QByteArrayLiteral("PK\x01\x02"), name);
}

inline qsizetype localHeaderOf(const QByteArray &zip, const QByteArray &name)
{
    return headerOf(zip, QByteArrayLiteral("PK\x03\x04"), name);
}

inline void patch16(QByteArray &zip, qsizetype at, quint16 value)
{
    qToLittleEndian(value, zip.data() + at);
}

inline void patch32(QByteArray &zip, qsizetype at, quint32 value)
{
    qToLittleEndian(value, zip.data() + at);
}

} // namespace pkgtest
