#include "DeviceLogin.h"

#include "LibraryLogging.h"
#include "MeuHinarioClient.h"

#include <QCoreApplication>

namespace fourclip::meuhinario {

DeviceLogin::DeviceLogin(MeuHinarioClient *client, QObject *parent)
    : QObject(parent)
    , m_client(client)
{
    m_pollTimer.setSingleShot(true);
    connect(&m_pollTimer, &QTimer::timeout, this, &DeviceLogin::poll);
}

void DeviceLogin::start(const QString &deviceName)
{
    if (!m_client)
        return;
    cancel();
    setState(State::Requesting);
    const int round = m_round;
    m_client->requestDeviceCode(deviceName, this, [this, round](const ApiResult<DeviceCode> &result) {
        if (round == m_round)
            onCode(result);
    });
}

void DeviceLogin::cancel()
{
    ++m_round;
    m_pollTimer.stop();
    resetCode();
    setState(State::Idle);
}

void DeviceLogin::onCode(const ApiResult<DeviceCode> &result)
{
    if (!result.ok()) {
        setState(State::Failed, fourclip::meuhinario::errorText(result.error));
        return;
    }
    m_code = result.value;
    m_intervalSeconds = m_code.intervalSeconds;
    m_expiresAt = QDateTime::currentDateTimeUtc().addSecs(m_code.expiresInSeconds);
    m_clock.start();
    emit codeChanged();
    setState(State::WaitingApproval);
    scheduleNextPoll();
}

void DeviceLogin::scheduleNextPoll()
{
    m_pollTimer.start(m_second * m_intervalSeconds);
}

void DeviceLogin::poll()
{
    if (hasExpired()) {
        setState(State::Expired);
        return;
    }
    const int round = m_round;
    m_client->pollDeviceToken(m_code.deviceCode, this, [this, round](const ApiResult<DevicePoll> &result) {
        if (round == m_round)
            onPoll(result);
    });
}

void DeviceLogin::onPoll(const ApiResult<DevicePoll> &result)
{
    switch (result.error) {
    case ApiError::None: onPollStatus(result.value); return;
    case ApiError::Network:
    case ApiError::Server:
        qCInfo(lcMeuHinario) << "login por código: servidor indisponível, tentando de novo";
        scheduleNextPoll();
        return;
    default: setState(State::Failed, fourclip::meuhinario::errorText(result.error)); return;
    }
}

void DeviceLogin::onPollStatus(const DevicePoll &poll)
{
    switch (poll.status) {
    case DevicePoll::Status::Pending: scheduleNextPoll(); return;
    case DevicePoll::Status::SlowDown:
        m_intervalSeconds += SlowDownStepSeconds;
        scheduleNextPoll();
        return;
    case DevicePoll::Status::Expired: setState(State::Expired); return;
    case DevicePoll::Status::Denied: setState(State::Denied); return;
    case DevicePoll::Status::Granted: break;
    }
    setState(State::Approved);
    emit approved(poll.grant);
}

bool DeviceLogin::hasExpired() const
{
    return m_clock.isValid() && std::chrono::milliseconds(m_clock.elapsed()) >= m_second * m_code.expiresInSeconds;
}

void DeviceLogin::setState(State state, const QString &errorText)
{
    if (state == m_state && errorText == m_errorText)
        return;
    m_state = state;
    m_errorText = errorText;
    emit stateChanged();
}

void DeviceLogin::resetCode()
{
    const bool hadCode = !m_code.userCode.isEmpty();
    m_code = {};
    m_expiresAt = {};
    m_intervalSeconds = 0;
    m_clock.invalidate();
    if (hadCode)
        emit codeChanged();
}

} // namespace fourclip::meuhinario
