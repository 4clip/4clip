#include "OnAirSourceUpdates.h"

#include "InputModel.h"
#include "Logging.h"
#include "OverlayController.h"
#include "SwitcherController.h"

#include <QList>

namespace fourclip {

OnAirSourceUpdates::OnAirSourceUpdates(Parts parts, QObject *parent)
    : QObject(parent)
    , m_engine(parts.engine)
    , m_inputs(parts.inputs)
    , m_switcher(parts.switcher)
    , m_overlays(parts.overlays)
{
    Q_ASSERT(parts.engine && m_inputs && m_switcher && m_overlays);
    connect(m_switcher, &SwitcherController::programIdChanged, this, &OnAirSourceUpdates::flush);
    connect(m_switcher, &SwitcherController::transitioningChanged, this, &OnAirSourceUpdates::flush);
    connect(m_overlays, &OverlayController::channelsChanged, this, &OnAirSourceUpdates::flush);
    connect(m_inputs, &InputModel::modelReset, this, [this] { m_pending.clear(); });
}

bool OnAirSourceUpdates::update(InputId input)
{
    const Input *current = m_inputs->find(input);
    if (!current || !m_engine)
        return true; // nada a recriar
    if (visibleNow().contains(input)) {
        m_pending.insert(input);
        qCInfo(lcSwitcher) << "Fonte do input" << input << "recriada quando sair do ar";
        return false;
    }
    m_pending.remove(input);
    m_engine->updateInput(*current);
    return true;
}

// Program, o que entra numa transição, os overlays e as camadas de cada um deles.
QSet<InputId> OnAirSourceUpdates::visibleNow() const
{
    QList<InputId> queue{m_switcher->programId(), m_switcher->incomingId()};
    for (InputId channel : m_overlays->channels())
        queue.append(channel);
    QSet<InputId> visible;
    while (!queue.isEmpty()) {
        const InputId id = queue.takeFirst();
        const Input *input = m_inputs->find(id);
        if (!input || visible.contains(id))
            continue;
        visible.insert(id);
        for (const InputLayer &layer : input->layers)
            queue.append(layer.input);
    }
    return visible;
}

void OnAirSourceUpdates::flush()
{
    if (m_pending.isEmpty() || !m_engine)
        return;
    const QSet<InputId> visible = visibleNow();
    const QSet<InputId> pending = m_pending;
    for (InputId id : pending) {
        if (visible.contains(id))
            continue;
        m_pending.remove(id);
        if (const Input *input = m_inputs->find(id))
            m_engine->updateInput(*input);
    }
}

} // namespace fourclip
