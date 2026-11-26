#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QtQml/qqmlregistration.h>
#include <QTimer>

#include <chrono>

namespace fourclip {

class LicenseServer;
struct DeviceCodeReply;
struct DevicePollReply;

// Login da conta do 4clip por código no navegador (device flow): pede um código ao servidor, o
// operador confirma em verificationUrl (já logado no site) e consultamos a cada `interval`
// segundos até aprovar, negar ou expirar. Falha de rede durante a espera só tenta de novo.
// O link "Abrir o 4clip" da conta (redeem) chega já aprovado: uma troca só, sem código na tela.
// Guardar o token é de quem ouve approved() (LicenseController).
class AccountLogin : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App.license")
    Q_PROPERTY(State state READ state NOTIFY stateChanged)
    Q_PROPERTY(QString userCode READ userCode NOTIFY codeChanged)
    Q_PROPERTY(QString verificationUrl READ verificationUrl NOTIFY codeChanged)

public:
    // LinkExpired: o link da conta venceu ou já foi usado.
    enum class State { Idle, Requesting, WaitingApproval, Approved, Denied, Expired, LinkExpired, Failed };
    Q_ENUM(State)

    static constexpr int SlowDownStepSecs = 5;

    AccountLogin(LicenseServer *server, QObject *parent = nullptr);

    // Duração de "um segundo" do servidor; os testes encurtam.
    void setSecondDuration(std::chrono::milliseconds duration) { m_second = duration; }

    void start(const QString &deviceName);
    // Troca o código do link fourclip://signin pelo token.
    void redeem(const QString &code, const QString &deviceName);
    Q_INVOKABLE void cancel();

    State state() const { return m_state; }
    QString userCode() const { return m_userCode; }
    QString verificationUrl() const { return m_verificationUrl; }

signals:
    void stateChanged();
    void codeChanged();
    void approved(const QString &token);

private:
    void onCode(const DeviceCodeReply &reply);
    void poll();
    void onPoll(const DevicePollReply &reply);
    void onRedeemed(const DevicePollReply &reply);
    void finishApproved(const QString &token);
    void endWithoutCode(State state);
    void scheduleNextPoll();
    void setState(State state);
    void setCode(const QString &userCode, const QString &url);

    LicenseServer *m_server;
    QTimer m_pollTimer;
    QElapsedTimer m_clock;
    std::chrono::milliseconds m_second{1000};
    State m_state = State::Idle;
    QString m_deviceCode;
    QString m_userCode;
    QString m_verificationUrl;
    int m_intervalSecs = 0;
    int m_expiresInSecs = 0;
    int m_round = 0; // descarta respostas de um login cancelado ou recomeçado
};

} // namespace fourclip
