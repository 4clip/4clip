#pragma once

#include "ApiResult.h"
#include "LibraryTypes.h"

#include <QDateTime>
#include <QElapsedTimer>
#include <QObject>
#include <QPointer>
#include <QTimer>

#include <chrono>

namespace fourclip::meuhinario {

class MeuHinarioClient;

// Login por código no navegador (device flow). start() pede um código ao Meu Hinário; o
// operador abre verificationUri e digita userCode (ou abre verificationUriComplete). Enquanto
// isso consultamos o servidor a cada `interval` segundos (+5 s a cada slow_down) até aprovar,
// negar ou expirar. Ao aprovar, approved() entrega o token e o usuário: guardar o token
// (Keychain) é de quem ouve o sinal, não daqui.
//
// Falha de rede ou 5xx durante a espera não encerra o login: a próxima consulta tenta de novo.
class DeviceLogin : public QObject
{
    Q_OBJECT
    Q_PROPERTY(State state READ state NOTIFY stateChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY stateChanged)
    Q_PROPERTY(QString userCode READ userCode NOTIFY codeChanged)
    Q_PROPERTY(QString verificationUri READ verificationUri NOTIFY codeChanged)
    Q_PROPERTY(QString verificationUriComplete READ verificationUriComplete NOTIFY codeChanged)
    Q_PROPERTY(QDateTime expiresAt READ expiresAt NOTIFY codeChanged)

public:
    enum class State { Idle, Requesting, WaitingApproval, Approved, Denied, Expired, Failed };
    Q_ENUM(State)

    static constexpr int SlowDownStepSeconds = 5;

    explicit DeviceLogin(MeuHinarioClient *client, QObject *parent = nullptr);

    // Duração de "um segundo" do servidor. Os testes encurtam para não esperar de verdade.
    void setSecondDuration(std::chrono::milliseconds duration) { m_second = duration; }

    Q_INVOKABLE void start(const QString &deviceName);
    Q_INVOKABLE void cancel();

    State state() const { return m_state; }
    QString errorText() const { return m_errorText; }
    QString userCode() const { return m_code.userCode; }
    QString verificationUri() const { return m_code.verificationUri; }
    QString verificationUriComplete() const { return m_code.verificationUriComplete; }
    QDateTime expiresAt() const { return m_expiresAt; }
    int pollIntervalSeconds() const { return m_intervalSeconds; }

signals:
    void stateChanged();
    void codeChanged();
    void approved(const fourclip::meuhinario::DeviceGrant &grant);

private:
    void onCode(const ApiResult<DeviceCode> &result);
    void scheduleNextPoll();
    void poll();
    void onPoll(const ApiResult<DevicePoll> &result);
    void onPollStatus(const DevicePoll &poll);
    bool hasExpired() const;
    void setState(State state, const QString &errorText = {});
    void resetCode();

    QPointer<MeuHinarioClient> m_client;
    QTimer m_pollTimer;
    QElapsedTimer m_clock;
    std::chrono::milliseconds m_second{1000};
    State m_state = State::Idle;
    QString m_errorText;
    DeviceCode m_code;
    QDateTime m_expiresAt;
    int m_intervalSeconds = 0;
    int m_round = 0; // descarta respostas de um login cancelado ou recomeçado
};

} // namespace fourclip::meuhinario
