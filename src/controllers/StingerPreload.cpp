#include "StingerPreload.h"

#include "Engine.h"
#include "InputModel.h"
#include "Logging.h"
#include "TransitionsController.h"

#include <QFileInfo>

#include <utility>

namespace fourclip {

StingerPreload::StingerPreload(Parts parts, QObject *parent)
    : QObject(parent)
    , m_engine(parts.engine)
    , m_inputs(parts.inputs)
    , m_transitions(parts.transitions)
    , m_exists(parts.exists ? std::move(parts.exists)
                            : PlayableTransition::FileExists([](const QString &file) { return QFileInfo::exists(file); }))
{
    Q_ASSERT(parts.engine && parts.inputs && parts.transitions);
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(DebounceMs);
    connect(&m_debounce, &QTimer::timeout, this, &StingerPreload::push);
    connect(m_transitions, &TransitionsController::buttonsChanged, this, &StingerPreload::schedule);
    watchInputs();
    schedule();
}

// Só o que muda a transição de um input: os papéis de execução (tempo de mídia, sinal) mudam
// várias vezes por segundo e chegam com a lista de papéis; uma edição chega sem ela.
void StingerPreload::watchInputs()
{
    connect(m_inputs, &QAbstractItemModel::modelReset, this, &StingerPreload::schedule);
    connect(m_inputs, &QAbstractItemModel::rowsInserted, this, &StingerPreload::schedule);
    connect(m_inputs, &QAbstractItemModel::rowsRemoved, this, &StingerPreload::schedule);
    connect(m_inputs, &QAbstractItemModel::rowsMoved, this, &StingerPreload::schedule);
    connect(m_inputs, &QAbstractItemModel::dataChanged, this,
            [this](const QModelIndex &, const QModelIndex &, const QList<int> &roles) {
                if (roles.isEmpty())
                    schedule();
            });
}

QList<StingerSettings> StingerPreload::wanted() const
{
    QList<StingerSettings> stingers;
    if (!m_transitions || !m_inputs)
        return stingers;
    for (const TransitionSpec &button : m_transitions->buttons())
        collect(button, stingers);
    for (const Input &input : m_inputs->inputs()) {
        if (input.transition)
            collect(*input.transition, stingers);
    }
    return stingers;
}

void StingerPreload::collect(const TransitionSpec &spec, QList<StingerSettings> &into) const
{
    const PlayableTransition playable = PlayableTransition::of(spec, m_exists);
    if (playable.spec.kind != TransitionKind::Stinger)
        return;
    const StingerSettings stinger = playable.spec.stinger.normalized();
    if (!into.contains(stinger))
        into.append(stinger);
}

void StingerPreload::push()
{
    const QList<StingerSettings> stingers = wanted();
    if (!m_engine || stingers == m_sent)
        return;
    m_sent = stingers;
    qCDebug(lcSwitcher) << "Stingers para pré-carregar:" << stingers.size();
    m_engine->preloadStingers(stingers);
}

} // namespace fourclip
