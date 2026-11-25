#include "InputSignalWatch.h"

#include "Engine.h"
#include "InputModel.h"
#include "InputSignal.h"
#include "Logging.h"

namespace fourclip {

InputSignalWatch::InputSignalWatch(Engine *engine, InputModel *inputs, Clock clock, QObject *parent)
    : QObject(parent)
    , m_inputs(inputs)
    , m_clock(clock ? std::move(clock) : Clock([] { return QDateTime::currentDateTimeUtc(); }))
{
    Q_ASSERT(engine && inputs);
    connect(engine, &Engine::inputSignalChanged, this, &InputSignalWatch::onEngineSignal);
    connect(inputs, &QAbstractItemModel::modelReset, this, [this] {
        m_lostSince.clear();
        m_failed.clear();
    });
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
    noteFailure(inputId, signal);
}

// "Reconectar" com a porta ainda tomada passa por Connecting e volta à mesma falha: é a mesma
// falha, sem outro aviso. Só depois de o sinal chegar (Live) uma falha nova avisa de novo.
void InputSignalWatch::noteFailure(int inputId, int signal)
{
    if (signal == InputSignal::Live) {
        m_failed.remove(inputId);
        return;
    }
    const QString reason = InputSignal::reason(InputSignal::Value(signal));
    if (reason.isEmpty() || m_failed.value(inputId, InputSignal::None) == signal)
        return;
    m_failed.insert(inputId, signal);
    qCInfo(lcSwitcher) << "Sinal falhou no input" << inputId << reason;
    emit signalFailed(inputId, signal);
}

void InputSignalWatch::forgetMissing()
{
    const auto missing = [this](auto item) { return !m_inputs->contains(item.key()); };
    m_lostSince.removeIf(missing);
    m_failed.removeIf(missing);
}

} // namespace fourclip
