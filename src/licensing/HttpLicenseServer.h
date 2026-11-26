#pragma once

#include "LicenseServer.h"

#include <QJsonObject>
#include <QObject>
#include <QUrl>

class QNetworkAccessManager;
class QNetworkReply;

namespace fourclip {

// LicenseServer pela API /api/v1 do 4clip-conta (docs/LICENCA-DESENHO.md).
class HttpLicenseServer final : public QObject, public LicenseServer
{
    Q_OBJECT

public:
    HttpLicenseServer(QNetworkAccessManager *network, QUrl base, QObject *parent = nullptr);

    // Endereço do servidor: FOURCLIP_LICENSE_SERVER (ambiente) ou o do build.
    static QUrl configuredBase();

    void requestLicense(const QString &token, const MachineIdentity &machine, Callback<LicenseReply> done) override;
    void moveLicenseHere(const QString &token, const MachineIdentity &machine, Callback<LicenseReply> done) override;
    void releaseMachine(const QString &token, const QString &fingerprint, Callback<ReleaseReply> done) override;
    void revokeToken(const QString &token) override;
    void startDeviceLogin(const QString &deviceName, Callback<DeviceCodeReply> done) override;
    void pollDeviceLogin(const QString &deviceCode, Callback<DevicePollReply> done) override;
    void redeemSignInLink(const QString &code, const QString &deviceName, Callback<DevicePollReply> done) override;

private:
    using JsonHandler = std::function<void(int status, const QJsonObject &body)>;

    void send(const QByteArray &verb, const QString &path, const QString &token, const QJsonObject &body,
              JsonHandler handler);
    void postForToken(const QString &path, const QJsonObject &body, Callback<DevicePollReply> done);
    void postLicense(const QString &path, const QString &token, const MachineIdentity &machine,
                     Callback<LicenseReply> done);

    QNetworkAccessManager *m_network;
    QUrl m_base;
};

} // namespace fourclip
