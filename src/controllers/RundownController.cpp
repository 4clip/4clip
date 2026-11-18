#include "RundownController.h"

#include "InputModel.h"
#include "RundownEditor.h"
#include "RundownModel.h"
#include "RundownPlayback.h"
#include "RundownTime.h"
#include "SwitcherController.h"

namespace take {

namespace {

constexpr qint64 MsPerMinute = 60 * 1000;

RundownSelection::Mode selectionMode(int modifiers)
{
    // No macOS o Qt entrega Cmd como ControlModifier.
    if (modifiers & Qt::ShiftModifier)
        return RundownSelection::Mode::Extend;
    if (modifiers & (Qt::ControlModifier | Qt::MetaModifier))
        return RundownSelection::Mode::Toggle;
    return RundownSelection::Mode::Replace;
}

} // namespace

RundownController::RundownController(InputModel *inputs, SwitcherController *switcher, QObject *parent)
    : QObject(parent)
    , m_inputs(inputs)
    , m_switcher(switcher)
    , m_model(new RundownModel(inputs, this))
    , m_playback(new RundownPlayback(m_rundown, inputs, switcher, this))
{
    Q_ASSERT(m_inputs && m_switcher);
    connect(m_playback, &RundownPlayback::changed, this, &RundownController::updateMarks);
    // Input apagado do projeto (ou projeto trocado): os itens dele saem da programação.
    connect(inputs, &QAbstractItemModel::rowsRemoved, this, &RundownController::dropMissingInputs);
    connect(inputs, &QAbstractItemModel::modelReset, this, &RundownController::dropMissingInputs);
}

void RundownController::reset(const Rundown &rundown)
{
    m_rundown = rundown;
    RundownEditor editor(m_rundown);
    editor.normalize();
    editor.keepInputs([this](InputId input) { return m_inputs->contains(input); });
    m_selection.clear();
    m_playback->reset();
    commit();
}

QString RundownController::startTime() const
{
    return RundownTime::formatClock(m_rundown.startMinute * MsPerMinute);
}

bool RundownController::canUngroup() const
{
    for (const RundownItemId id : m_selection.ids()) {
        const RundownItem *item = m_rundown.item(id);
        if (item && item->block != NoBlock)
            return true;
    }
    return false;
}

void RundownController::addInput(int inputId)
{
    if (!m_inputs->contains(inputId))
        return;
    RundownEditor(m_rundown).add(inputId);
    commit();
}

void RundownController::remove(int itemId)
{
    if (RundownEditor(m_rundown).remove({itemId}))
        commit();
}

void RundownController::move(int itemId, int toIndex, int blockId)
{
    if (RundownEditor(m_rundown).move(itemId, toIndex, blockId))
        commit();
}

void RundownController::dropOn(int itemId, int targetItemId)
{
    if (RundownEditor(m_rundown).dropOn(itemId, targetItemId, newBlockName()))
        commit();
}

void RundownController::click(int itemId, int modifiers)
{
    const RundownSelection::Mode mode = selectionMode(modifiers);
    if (m_selection.click(itemId, mode, m_model->order())) {
        updateMarks();
        emit selectionChanged();
    }
    if (mode == RundownSelection::Mode::Replace)
        m_playback->cue(itemId);
}

void RundownController::clearSelection()
{
    if (!m_selection.clear())
        return;
    updateMarks();
    emit selectionChanged();
}

void RundownController::groupSelected()
{
    if (RundownEditor(m_rundown).group(m_selection.ids(), newBlockName()) != NoBlock)
        commit();
}

void RundownController::ungroupSelected()
{
    if (RundownEditor(m_rundown).ungroup(m_selection.ids()))
        commit();
}

void RundownController::renameBlock(int blockId, const QString &name)
{
    if (RundownEditor(m_rundown).renameBlock(blockId, name))
        commit();
}

void RundownController::setBlockAutoAdvance(int blockId, bool enabled)
{
    if (RundownEditor(m_rundown).setAutoAdvance(blockId, enabled))
        commit();
}

bool RundownController::setStartTime(const QString &text)
{
    const int minute = RundownTime::parseClock(text);
    if (minute < 0)
        return false;
    if (RundownEditor(m_rundown).setStartMinute(minute))
        commit();
    return true;
}

bool RundownController::setPlannedDuration(int itemId, const QString &text)
{
    const int ms = RundownTime::parseDurationMs(text);
    if (ms <= 0 || !m_rundown.item(itemId))
        return false;
    if (RundownEditor(m_rundown).setPlannedMs(itemId, ms))
        commit();
    return true;
}

void RundownController::take(int itemId)
{
    m_playback->take(itemId);
}

void RundownController::takeNext()
{
    m_playback->take(m_playback->next());
}

// Depois de toda edição: modelo sincronizado, seleção e marcas revalidadas, avisos.
// selectionChanged sempre: canUngroup depende dos blocos, que podem ter mudado.
void RundownController::commit()
{
    m_model->sync(m_rundown);
    m_selection.keepOnly(m_model->order());
    m_playback->rundownChanged();
    updateMarks();
    emit changed();
    emit selectionChanged();
}

void RundownController::updateMarks()
{
    m_model->setMarks({m_playback->onAir(), m_playback->preview(), m_playback->next(), m_selection.ids()});
}

void RundownController::dropMissingInputs()
{
    if (RundownEditor(m_rundown).keepInputs([this](InputId input) { return m_inputs->contains(input); }))
        commit();
}

QString RundownController::newBlockName() const
{
    return tr("Bloco %1").arg(m_rundown.blocks.size() + 1);
}

} // namespace take
