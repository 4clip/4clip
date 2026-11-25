#include "ExternalPluginStatus.h"

namespace fourclip {

ExternalPluginStatus::ExternalPluginStatus(QObject *parent)
    : QObject(parent)
{
}

QString ExternalPluginStatus::failureReason() const
{
    switch (m_failure) {
    case Failure::None:
        return {};
    case Failure::TooManyCrashes:
        // Sem número: são MaxRestarts + 1 quedas dentro de RestartPolicy::WindowMs.
        return tr("O plugin caiu várias vezes seguidas e não será reiniciado.");
    case Failure::FailedToStart:
        return tr("Não foi possível iniciar o plugin.");
    }
    return {};
}

void ExternalPluginStatus::begin()
{
    m_restarts = 0;
    m_failure = Failure::None;
    m_state = State::Starting;
    emit stateChanged();
}

void ExternalPluginStatus::setState(State state)
{
    if (m_state == state)
        return;
    m_state = state;
    emit stateChanged();
}

void ExternalPluginStatus::countRestart()
{
    ++m_restarts;
    emit stateChanged();
}

void ExternalPluginStatus::fail(Failure failure)
{
    m_failure = failure;
    m_state = State::Failed;
    emit stateChanged();
}

void ExternalPluginStatus::appendOutput(const QByteArray &chunk)
{
    m_log.append(chunk);
    if (chunk.contains('\n'))
        emit logChanged();
}

void ExternalPluginStatus::flushOutput()
{
    m_log.flush();
    emit logChanged();
}

void ExternalPluginStatus::retranslate()
{
    if (m_failure != Failure::None)
        emit stateChanged();
}

} // namespace fourclip
