#include "InputSignalWatch.h"

#include "Engine.h"
#include "InputModel.h"
#include "InputSignal.h"
#include "Logging.h"

namespace take {

InputSignalWatch::InputSignalWatch(Engine *engine, InputModel *inputs, Clock clock, QObject *parent)
    : QObject(parent)
    , m_inputs(inputs)
    , m_clock(clock ? std::move(clock) : Clock([] { return QDateTime::currentDateTimeUtc(); }))
{
    Q_ASSERT(engine && inputs);
    connect(engine, &Engine::inputSignalChanged, this, &InputSignalWatch::onEngineSignal);
    connect(inputs, &QAbstractItemModel::modelReset, this, [this] { m_lostSince.clear(); });
    connect(inputs, &QAbstractItemModel::rowsRemoved, this, &InputSignalWatch::forgetMissing);
}

void InputSignalWatch::onEngineSignal(int inputId, int signal)
{
    if (!m_inputs || !m_inputs->contains(inputId))
        return;
    const int previous = m_inputs->signalOf(inputId);
    m_inputs->setSignal(inputId, signal);
    if (previous == InputSignal::Live && signal == InputSignal::Lost) {
        qCInfo(lcSwitcher) << "Sinal perdido no input" << inputId;
        m_lostSince.insert(inputId, m_clock());
        emit signalLost(inputId);
    } else if (signal == InputSignal::Live && m_lostSince.contains(inputId)) {
        const qint64 downtimeMs = m_lostSince.take(inputId).msecsTo(m_clock());
        qCInfo(lcSwitcher) << "Sinal de volta no input" << inputId << "depois de" << downtimeMs << "ms";
        emit signalRestored(inputId, downtimeMs);
    }
}

void InputSignalWatch::forgetMissing()
{
    for (auto it = m_lostSince.begin(); it != m_lostSince.end();) {
        if (m_inputs->contains(it.key()))
            ++it;
        else
            it = m_lostSince.erase(it);
    }
}

} // namespace take
