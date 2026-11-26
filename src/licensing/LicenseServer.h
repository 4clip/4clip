#pragma once

#include "MachineIdentity.h"

#include <QByteArray>
#include <QDateTime>
#include <QString>

#include <functional>

namespace fourclip {

// Resposta do pedido de licença (POST /api/v1/license do 4clip-conta).
struct LicenseReply
{
    enum class Kind {
        Licensed,     // licença assinada em `license`
        MachineLimit, // a conta já tem outro computador ativo (`otherMachine`)
        ReleaseLimit, // trocas de computador esgotadas até `nextReleaseAt`
        Unauthorized, // token recusado: entrar de novo
        Failed        // sem internet ou servidor fora do ar: nada muda
    };

    static LicenseReply of(Kind kind)
    {
        LicenseReply reply;
        reply.kind = kind;
        return reply;
    }

    Kind kind = Kind::Failed;
    QByteArray license;
    bool trialUsed = false; // o teste deste computador já foi usado por outra conta
    QString accountName;
    QString accountEmail;
    QString subscriptionUrl;
    QString otherMachine;
    int releasesLeft = 0;
    QDateTime nextReleaseAt;
};

// Resposta de "Liberar este computador" (DELETE /api/v1/machines/current).
struct ReleaseReply
{
    enum class Kind { Released, ReleaseLimit, Unauthorized, Failed };

    static ReleaseReply of(Kind kind, const QDateTime &nextReleaseAt = {})
    {
        ReleaseReply reply;
        reply.kind = kind;
        reply.nextReleaseAt = nextReleaseAt;
        return reply;
    }

    Kind kind = Kind::Failed;
    QDateTime nextReleaseAt;
};

// Login por código no navegador (device flow, igual ao do Meu Hinário).
struct DeviceCodeReply
{
    bool ok = false;
    QString deviceCode;
    QString userCode;
    QString verificationUrl; // já com o código
    int expiresInSecs = 0;
    int intervalSecs = 5;
};

// Também a resposta da troca do link "Abrir o 4clip" (só Approved, Expired ou Failed).
struct DevicePollReply
{
    enum class Status { Pending, SlowDown, Approved, Denied, Expired, Failed };

    static DevicePollReply of(Status status, const QString &token = {})
    {
        DevicePollReply reply;
        reply.status = status;
        reply.token = token;
        return reply;
    }

    Status status = Status::Failed;
    QString token;
};

// Porta para o servidor de contas e licenças. Interface para os testes usarem um servidor falso.
class LicenseServer
{
public:
    template<typename T>
    using Callback = std::function<void(const T &)>;

    virtual ~LicenseServer() = default;

    virtual void requestLicense(const QString &token, const MachineIdentity &machine, Callback<LicenseReply> done) = 0;
    // "Usar neste computador": libera o outro computador da conta e ativa este.
    virtual void moveLicenseHere(const QString &token, const MachineIdentity &machine, Callback<LicenseReply> done) = 0;
    virtual void releaseMachine(const QString &token, const QString &fingerprint, Callback<ReleaseReply> done) = 0;
    virtual void revokeToken(const QString &token) = 0;

    virtual void startDeviceLogin(const QString &deviceName, Callback<DeviceCodeReply> done) = 0;
    virtual void pollDeviceLogin(const QString &deviceCode, Callback<DevicePollReply> done) = 0;
    // Link "Abrir o 4clip" da conta: troca o código de uso único pelo token.
    virtual void redeemSignInLink(const QString &code, const QString &deviceName, Callback<DevicePollReply> done) = 0;
};

} // namespace fourclip
