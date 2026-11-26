#pragma once

#include "Ed25519Signer.h"
#include "LicenseKeys.h"
#include "LicenseServer.h"
#include "LicenseStorage.h"

#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>

#include <functional>

// Servidor de licenças de mentira: assina com uma chave gerada no teste, como o 4clip-conta.
namespace licensetest {

inline QString fingerprint(char seed = 'a')
{
    return QString(64, QLatin1Char(seed));
}

struct Signer
{
    fourclip::plugin::packages::Ed25519KeyPair pair = *fourclip::plugin::packages::Ed25519KeyPair::generate();

    fourclip::LicenseKeys keys(const QString &keyId = QStringLiteral("test")) const
    {
        fourclip::LicenseKeys keys;
        keys.add(keyId, pair.publicKey);
        return keys;
    }

    QByteArray sign(QJsonObject payload) const
    {
        payload.insert(QStringLiteral("v"), payload.value(QStringLiteral("v")).toInt(1));
        if (!payload.contains(QStringLiteral("kid")))
            payload.insert(QStringLiteral("kid"), QStringLiteral("test"));
        const QByteArray json = QJsonDocument(payload).toJson(QJsonDocument::Compact);
        const QByteArray signature = fourclip::plugin::packages::Ed25519Signer(pair.privateKey).sign(json);
        const auto options = QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals;
        return json.toBase64(options) + '.' + signature.toBase64(options);
    }

    // Licença como o servidor assina: `state`, fim do direito, se renova e validade offline.
    QByteArray license(const QString &state, const QDateTime &issued, const QDateTime &until, int offlineDays,
                       bool renews, const QString &machine = fingerprint()) const
    {
        QJsonObject payload{{QStringLiteral("sub"), QStringLiteral("7")},
                            {QStringLiteral("machine"), machine},
                            {QStringLiteral("state"), state},
                            {QStringLiteral("plan"), QStringLiteral("monthly")},
                            {QStringLiteral("renews"), renews},
                            {QStringLiteral("iat"), issued.toSecsSinceEpoch()},
                            {QStringLiteral("exp"), issued.addDays(offlineDays).toSecsSinceEpoch()}};
        if (until.isValid()) {
            payload.insert(QStringLiteral("until"), until.toSecsSinceEpoch());
            if (!renews && until < issued.addDays(offlineDays))
                payload.insert(QStringLiteral("exp"), until.toSecsSinceEpoch());
        }
        return sign(payload);
    }
};

class MemoryLicenseStorage final : public fourclip::LicenseStorage
{
public:
    fourclip::StoredLicense stored;
    int saves = 0;

    fourclip::StoredLicense load() const override { return stored; }
    void save(const fourclip::StoredLicense &license) override
    {
        stored = license;
        ++saves;
    }
    void clear() override { stored = {}; }
};

// Guarda os pedidos; o teste responde quando quiser com reply*().
class FakeLicenseServer final : public fourclip::LicenseServer
{
public:
    Callback<fourclip::LicenseReply> pendingLicense;
    Callback<fourclip::ReleaseReply> pendingRelease;
    Callback<fourclip::DeviceCodeReply> pendingCode;
    Callback<fourclip::DevicePollReply> pendingPoll;
    Callback<fourclip::DevicePollReply> pendingRedeem;
    QString lastSignInCode;
    QString lastDeviceName;
    QStringList calls;
    QString lastToken;

    void requestLicense(const QString &token, const fourclip::MachineIdentity &, Callback<fourclip::LicenseReply> done) override
    {
        record(QStringLiteral("license"), token);
        pendingLicense = std::move(done);
    }
    void moveLicenseHere(const QString &token, const fourclip::MachineIdentity &, Callback<fourclip::LicenseReply> done) override
    {
        record(QStringLiteral("replace"), token);
        pendingLicense = std::move(done);
    }
    void releaseMachine(const QString &token, const QString &, Callback<fourclip::ReleaseReply> done) override
    {
        record(QStringLiteral("release"), token);
        pendingRelease = std::move(done);
    }
    void revokeToken(const QString &token) override { record(QStringLiteral("revoke"), token); }
    void startDeviceLogin(const QString &, Callback<fourclip::DeviceCodeReply> done) override
    {
        record(QStringLiteral("device-code"), {});
        pendingCode = std::move(done);
    }
    void pollDeviceLogin(const QString &, Callback<fourclip::DevicePollReply> done) override
    {
        record(QStringLiteral("poll"), {});
        pendingPoll = std::move(done);
    }

    void redeemSignInLink(const QString &code, const QString &deviceName, Callback<fourclip::DevicePollReply> done) override
    {
        record(QStringLiteral("redeem"), {});
        lastSignInCode = code;
        lastDeviceName = deviceName;
        pendingRedeem = std::move(done);
    }

    void replyLicense(const fourclip::LicenseReply &reply) { std::exchange(pendingLicense, {})(reply); }
    void replyRelease(const fourclip::ReleaseReply &reply) { std::exchange(pendingRelease, {})(reply); }

private:
    void record(const QString &call, const QString &token)
    {
        calls << call;
        lastToken = token;
    }
};

inline fourclip::LicenseReply licensed(const QByteArray &license, bool trialUsed = false)
{
    fourclip::LicenseReply reply;
    reply.kind = fourclip::LicenseReply::Kind::Licensed;
    reply.license = license;
    reply.trialUsed = trialUsed;
    reply.accountEmail = QStringLiteral("midia@igreja.org");
    reply.subscriptionUrl = QStringLiteral("https://conta.fourclip.test/assinatura");
    return reply;
}

} // namespace licensetest
