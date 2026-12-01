#include "AccountLogin.h"

#include "LicenseServer.h"
#include "Logging.h"

namespace fourclip {

AccountLogin::AccountLogin(LicenseServer *server, QObject *parent) : QObject(parent), m_server(server)
{
    m_pollTimer.setSingleShot(true);
    connect(&m_pollTimer, &QTimer::timeout, this, &AccountLogin::poll);
}

void AccountLogin::start(const QString &deviceName)
{
    cancel();
    setState(State::Requesting);
    const int round = m_round;
    m_server->startDeviceLogin(deviceName, [this, round](const DeviceCodeReply &reply) {
        if (round == m_round)
            onCode(reply);
    });
}

void AccountLogin::redeem(const QString &code, const QString &deviceName)
{
    cancel();
    setState(State::Requesting);
    const int round = m_round;
    m_server->redeemSignInLink(code, deviceName, [this, round](const DevicePollReply &reply) {
        if (round == m_round)
            onRedeemed(reply);
    });
}

void AccountLogin::onRedeemed(const DevicePollReply &reply)
{
    using Status = DevicePollReply::Status;
    switch (reply.status) {
    case Status::Approved: finishApproved(reply.token); return;
    case Status::Failed: setState(State::Failed); return;
    default: setState(State::LinkExpired); return;
    }
}

void AccountLogin::cancel()
{
    ++m_round;
    m_pollTimer.stop();
    m_clock.invalidate();
    m_deviceCode.clear();
    setCode({}, {});
    setState(State::Idle);
}

void AccountLogin::onCode(const DeviceCodeReply &reply)
{
    if (!reply.ok) {
        setState(State::Failed);
        return;
    }
    m_deviceCode = reply.deviceCode;
    m_intervalSecs = reply.intervalSecs;
    m_expiresInSecs = reply.expiresInSecs;
    m_clock.start();
    setCode(reply.userCode, reply.verificationUrl);
    setState(State::WaitingApproval);
    scheduleNextPoll();
}

void AccountLogin::scheduleNextPoll()
{
    m_pollTimer.start(m_second * m_intervalSecs);
}

void AccountLogin::poll()
{
    if (std::chrono::milliseconds(m_clock.elapsed()) >= m_second * m_expiresInSecs) {
        endWithoutCode(State::Expired);
        return;
    }
    const int round = m_round;
    m_server->pollDeviceLogin(m_deviceCode, [this, round](const DevicePollReply &reply) {
        if (round == m_round)
            onPoll(reply);
    });
}

void AccountLogin::onPoll(const DevicePollReply &reply)
{
    using Status = DevicePollReply::Status;
    switch (reply.status) {
    case Status::SlowDown: m_intervalSecs += SlowDownStepSecs; [[fallthrough]];
    case Status::Pending: scheduleNextPoll(); return;
    case Status::Failed:
        qCInfo(lcLicense) << "login por código: servidor indisponível, tentando de novo";
        scheduleNextPoll();
        return;
    case Status::Denied: endWithoutCode(State::Denied); return;
    case Status::Expired: endWithoutCode(State::Expired); return;
    case Status::Approved: finishApproved(reply.token); return;
    }
}

// O código velho não serve mais: some da tela e o operador gera outro (LicenseController::signIn).
void AccountLogin::endWithoutCode(State state)
{
    ++m_round;
    m_pollTimer.stop();
    m_deviceCode.clear();
    setCode({}, {});
    setState(state);
}

void AccountLogin::finishApproved(const QString &token)
{
    setState(State::Approved);
    emit approved(token);
}

void AccountLogin::setState(State state)
{
    if (state == m_state)
        return;
    m_state = state;
    // No log de quem não conseguiu ativar a conta: até onde o login chegou.
    qCInfo(lcLicense) << "login da conta:" << state;
    emit stateChanged();
}

void AccountLogin::setCode(const QString &userCode, const QString &url)
{
    if (userCode == m_userCode && url == m_verificationUrl)
        return;
    m_userCode = userCode;
    m_verificationUrl = url;
    emit codeChanged();
}

} // namespace fourclip
