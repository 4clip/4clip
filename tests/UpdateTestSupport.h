#pragma once

#include "Ed25519Signer.h"
#include "PackageSignature.h"
#include "UpdateConfig.h"
#include "UpdateFeedSignature.h"

#include <QCryptographicHash>
#include <QJsonDocument>
#include <QJsonObject>

// Feed de atualização de teste: chave Ed25519 gerada na hora (só para o teste), feed com o pacote
// de um sistema e a assinatura no formato do airo-update.json.sig.
namespace updatetest {

using airo::plugin::packages::Ed25519KeyPair;
using airo::plugin::packages::Ed25519Signer;
using airo::plugin::packages::PackageSignature;

inline const QString Platform = QStringLiteral("test-platform");

struct TestKey
{
    Ed25519KeyPair pair = *Ed25519KeyPair::generate();

    QString id() const { return airo::UpdateFeedSignature::keyIdFor(pair.publicKey); }
    airo::plugin::packages::TrustedKeys trusted() const
    {
        return airo::UpdateFeedSignature::trustedKeysFrom({pair.publicKey.toBase64()});
    }
    QByteArray sign(const QByteArray &feed) const
    {
        return PackageSignature {id(), Ed25519Signer(pair.privateKey).sign(feed)}.toJson();
    }
};

inline QByteArray feedJson(const QString &version, const QUrl &packageUrl, const QByteArray &package,
                           const QString &platform = Platform)
{
    const QJsonObject entry {{QStringLiteral("name"), QStringLiteral("Airo-test.pkg")},
                             {QStringLiteral("url"), packageUrl.toString()},
                             {QStringLiteral("size"), package.size()},
                             {QStringLiteral("sha256"), QString::fromLatin1(QCryptographicHash::hash(
                                                            package, QCryptographicHash::Sha256).toHex())}};
    const QJsonObject root {{QStringLiteral("format"), 1},
                            {QStringLiteral("channel"), QStringLiteral("stable")},
                            {QStringLiteral("version"), version},
                            {QStringLiteral("publishedAt"), QStringLiteral("2026-12-02T12:00:00Z")},
                            {QStringLiteral("notes"), QStringLiteral("Novidade um\nCorreção dois")},
                            {QStringLiteral("packages"), QJsonObject {{platform, entry}}}};
    return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

inline airo::UpdateConfig config(const QUrl &feedUrl, const TestKey &key, const QString &current = QStringLiteral("0.1.2"))
{
    airo::UpdateConfig result;
    result.feedUrl = feedUrl;
    result.keys = key.trusted();
    result.platform = Platform;
    result.currentVersion = QVersionNumber::fromString(current);
    return result;
}

} // namespace updatetest
