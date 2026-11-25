#include "RundownPlayback.h"

#include "Engine.h"
#include "InputModel.h"
#include "Logging.h"
#include "RundownCues.h"
#include "SwitcherController.h"

namespace fourclip {

RundownPlayback::RundownPlayback(const Rundown &rundown, const InputModel *inputs, SwitcherController *switcher,
                                 QObject *parent)
    : QObject(parent)
    , m_rundown(rundown)
    , m_inputs(inputs)
    , m_switcher(switcher)
{
    connect(switcher, &SwitcherController::programIdChanged, this, &RundownPlayback::followProgram);
    connect(switcher, &SwitcherController::previewIdChanged, this, &RundownPlayback::followPreview);
    connect(inputs, &QAbstractItemModel::dataChanged, this, &RundownPlayback::onInputDataChanged);
}

RundownItemId RundownPlayback::next() const
{
    if (m_rundown.items.isEmpty())
        return NoRundownItem;
    const int index = m_rundown.indexOf(m_onAir);
    if (index < 0)
        return m_rundown.items.constFirst().id;
    return index + 1 < m_rundown.items.size() ? m_rundown.items.at(index + 1).id : NoRundownItem;
}

void RundownPlayback::cue(RundownItemId id)
{
    const RundownItem *item = m_rundown.item(id);
    if (!item || !m_switcher || m_switcher->transitioning())
        return;
    setMarks(m_onAir, id);
    m_switcher->selectPreview(item->input);
}

bool RundownPlayback::take(RundownItemId id)
{
    const RundownItem *item = m_rundown.item(id);
    if (!item || !m_switcher || m_switcher->transitioning())
        return false;
    const bool alreadyOnProgram = item->input == m_switcher->programId(); // antes do pedido (cópia)
    if (!runCue(id)) {
        emit cueRefused(id);
        return false;
    }
    if (alreadyOnProgram) {
        markOnAir(id);
        return true;
    }
    cue(id);
    m_switcher->quickPlay();
    return true;
}

// Item do input que já está no program (dois hinos seguidos no mesmo input Hinário): o pedido
// já trocou o conteúdo no ar; sem preview nem transição do input para ele mesmo, e o preview
// montado (a câmera) fica.
void RundownPlayback::markOnAir(RundownItemId id)
{
    if (id == m_onAir)
        return;
    m_previousOnAir = m_onAir;
    m_advancedFrom = NoRundownItem;
    setMarks(id, m_preview == id ? NoRundownItem : m_preview);
    if (m_preview == NoRundownItem)
        followPreview();
}

// Cópia do item: o plugin roda código nosso de volta e a lista pode mudar durante o pedido.
bool RundownPlayback::runCue(RundownItemId id)
{
    const RundownItem item = *m_rundown.item(id);
    if (item.cue.isEmpty())
        return true;
    const bool ran = m_cues && m_cues->run(item.input, item.cue);
    qCDebug(lcSwitcher) << "Programação: pedido" << item.cue.action << "do item" << id << (ran ? "rodou" : "recusado");
    return ran;
}

void RundownPlayback::reset()
{
    m_onAir = NoRundownItem;
    m_preview = NoRundownItem;
    m_previousOnAir = NoRundownItem;
    m_advancedFrom = NoRundownItem;
}

void RundownPlayback::rundownChanged()
{
    const auto valid = [this](RundownItemId id) { return m_rundown.item(id) ? id : NoRundownItem; };
    m_previousOnAir = valid(m_previousOnAir);
    setMarks(valid(m_onAir), valid(m_preview));
    if (m_switcher && m_onAir == NoRundownItem)
        followProgram();
    if (m_switcher && m_preview == NoRundownItem)
        followPreview();
}

// O item preferido se ele é desse input; senão o primeiro com o input depois do item no ar;
// senão o primeiro com o input desde o começo.
RundownItemId RundownPlayback::match(InputId input, RundownItemId preferred) const
{
    const RundownItem *wanted = m_rundown.item(preferred);
    if (wanted && wanted->input == input)
        return preferred;
    const int start = m_rundown.indexOf(m_onAir) + 1;
    const int count = int(m_rundown.items.size());
    for (int step = 0; step < count; ++step) {
        const RundownItem &item = m_rundown.items.at((start + step) % count);
        if (item.input == input)
            return item.id;
    }
    return NoRundownItem;
}

void RundownPlayback::followProgram()
{
    const RundownItemId onAir = match(m_switcher->programId(), m_preview);
    if (onAir == m_onAir)
        return;
    m_previousOnAir = m_onAir;
    m_advancedFrom = NoRundownItem;
    setMarks(onAir, m_preview);
}

// Depois de uma transição o que estava no ar volta ao preview: prefira o item que saiu do ar.
void RundownPlayback::followPreview()
{
    const InputId input = m_switcher->previewId();
    const RundownItem *current = m_rundown.item(m_preview);
    const bool keep = current && current->input == input && m_preview != m_onAir;
    setMarks(m_onAir, keep ? m_preview : match(input, m_previousOnAir));
}

void RundownPlayback::onInputDataChanged(const QModelIndex &top, const QModelIndex &bottom, const QList<int> &roles)
{
    if (!roles.isEmpty() && !roles.contains(InputModel::MediaStateRole))
        return;
    const RundownItem *item = m_rundown.item(m_onAir);
    const int row = item ? m_inputs->rowOf(item->input) : -1;
    if (row >= top.row() && row <= bottom.row())
        advanceIfEnded();
}

void RundownPlayback::advanceIfEnded()
{
    const RundownItem *item = m_rundown.item(m_onAir);
    if (!item || m_advancedFrom == m_onAir)
        return;
    const int row = m_inputs->rowOf(item->input);
    if (row < 0 || m_inputs->data(m_inputs->index(row), InputModel::MediaStateRole).toInt() != int(MediaState::Ended))
        return;
    const RundownBlock *block = m_rundown.block(item->block);
    const RundownItem *following = m_rundown.item(next());
    if (!block || !block->autoAdvance || !following || following->block != item->block)
        return;
    qCDebug(lcSwitcher) << "Programação: fim da mídia, avançando para o item" << following->id;
    m_advancedFrom = m_onAir;
    take(following->id);
}

void RundownPlayback::setMarks(RundownItemId onAir, RundownItemId preview)
{
    if (onAir == m_onAir && preview == m_preview)
        return;
    m_onAir = onAir;
    m_preview = preview;
    emit changed();
}

} // namespace fourclip
