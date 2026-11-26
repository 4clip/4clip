#include "RundownController.h"

#include "InputModel.h"
#include "Logging.h"
#include "RundownEditor.h"
#include "RundownModel.h"
#include "RundownPlayback.h"
#include "RundownSchedule.h"
#include "RundownTime.h"
#include "SwitcherController.h"

#include <algorithm>


namespace fourclip {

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
    , m_schedule(new RundownSchedule(m_rundown, this))
    , m_offers(m_rundown, inputs)
{
    Q_ASSERT(m_inputs && m_switcher);
    connect(m_playback, &RundownPlayback::changed, this, &RundownController::updateMarks);
    connect(m_playback, &RundownPlayback::cueRefused, this, &RundownController::showRefusal);
    connect(m_schedule, &RundownSchedule::due, this, &RundownController::startScheduledBlock);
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

void RundownController::retranslate()
{
    if (!m_problem.isEmpty())
        emit problemChanged();
}

void RundownController::setCues(RundownCues *cues)
{
    m_offers.setCues(cues);
    m_playback->setCues(cues);
}

void RundownController::addInput(int inputId)
{
    if (!m_inputs->contains(inputId))
        return;
    RundownEditor(m_rundown).add(inputId);
    commit();
}

QVariantList RundownController::cueOffers(int inputId) const
{
    return m_offers.offers(inputId);
}

void RundownController::addCue(int inputId, const QString &key)
{
    if (m_offers.add(inputId, key))
        commit();
}

void RundownController::addAllCues(int inputId)
{
    if (m_offers.addAll(inputId))
        commit();
}

void RundownController::dismissProblem()
{
    clearProblem();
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

bool RundownController::setBlockFixedTime(int blockId, const QString &text)
{
    const QString trimmed = text.trimmed();
    const int minute = trimmed.isEmpty() ? NoFixedMinute : RundownTime::parseClock(trimmed);
    // parseClock devolve -1 no texto inválido: só o texto vazio tira a hora marcada.
    if ((minute < 0 && !trimmed.isEmpty()) || !m_rundown.block(blockId))
        return false;
    if (RundownEditor(m_rundown).setFixedMinute(blockId, minute))
        commit();
    return true;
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
    if (m_playback->take(itemId))
        clearProblem();
}

void RundownController::takeNext()
{
    if (m_playback->take(m_playback->next()))
        clearProblem();
}

// Hora marcada chegou: o primeiro item do bloco vai ao ar, a não ser que o bloco já esteja no
// ar ou o operador já tenha passado dele (a programação nunca volta sozinha).
void RundownController::startScheduledBlock(RundownBlockId id)
{
    const auto first = std::find_if(m_rundown.items.cbegin(), m_rundown.items.cend(),
                                    [id](const RundownItem &item) { return item.block == id; });
    if (first == m_rundown.items.cend())
        return;
    const int firstIndex = int(first - m_rundown.items.cbegin());
    if (m_rundown.indexOf(m_playback->onAir()) >= firstIndex) {
        qCDebug(lcSwitcher) << "Hora marcada do bloco" << id << "ignorada: a programação já passou dele";
        return;
    }
    qCDebug(lcSwitcher) << "Hora marcada do bloco" << id << "levando o item" << first->id << "ao ar";
    take(first->id);
}

void RundownController::showRefusal(RundownItemId id)
{
    const RundownItem *item = m_rundown.item(id);
    if (!item)
        return;
    const Input *input = m_inputs->find(item->input);
    if (m_problem.show(item->cue.label, input ? input->name : QString()))
        emit problemChanged();
}

void RundownController::clearProblem()
{
    if (m_problem.clear())
        emit problemChanged();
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

} // namespace fourclip
