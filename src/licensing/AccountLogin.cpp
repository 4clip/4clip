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
        setState(State::Expired);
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
    case Status::Denied: setState(State::Denied); return;
    case Status::Expired: setState(State::Expired); return;
    case Status::Approved: break;
    }
    setState(State::Approved);
    emit approved(reply.token);
}

void AccountLogin::setState(State state)
{
    if (state == m_state)
        return;
    m_state = state;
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
