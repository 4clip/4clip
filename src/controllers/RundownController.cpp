#include "RundownController.h"

#include "InputModel.h"
#include "Logging.h"
#include "RundownAirTimer.h"
#include "RundownDetails.h"
#include "RundownEditor.h"
#include "RundownModel.h"
#include "RundownPlayback.h"
#include "RundownSchedule.h"
#include "RundownTime.h"
#include "SwitcherController.h"

#include <QScopedValueRollback>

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

RundownController::RundownController(InputModel *inputs, SwitcherController *switcher, OverlayController *overlays,
                                     QObject *parent)
    : QObject(parent)
    , m_inputs(inputs)
    , m_switcher(switcher)
    , m_model(new RundownModel(inputs, this))
    , m_playback(new RundownPlayback(m_rundown, inputs, switcher, this))
    , m_schedule(new RundownSchedule(m_rundown, this))
    , m_details(new RundownDetails(m_rundown, inputs, m_model, [this] { commit(); }, this))
    , m_airTimer(new RundownAirTimer(this))
    , m_overlayCues(overlays)
    , m_offers(m_rundown, inputs)
{
    Q_ASSERT(m_inputs && m_switcher && overlays);
    connect(m_playback, &RundownPlayback::changed, this, &RundownController::onPlaybackChanged);
    connect(m_playback, &RundownPlayback::cueRefused, this, &RundownController::showRefusal);
    connect(m_schedule, &RundownSchedule::due, this, &RundownController::startScheduledBlock);
    connect(m_schedule, &RundownSchedule::endDue, this, &RundownController::endScheduledBlock);
    connect(m_schedule, &RundownSchedule::itemDue, this, &RundownController::startScheduled);
    connect(m_airTimer, &RundownAirTimer::expired, this, &RundownController::airLimitExpired);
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

void RundownController::moveBlock(int blockId, int toIndex)
{
    if (RundownEditor(m_rundown).moveBlock(blockId, toIndex))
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

// O item marcado ou o primeiro do bloco marcado: a programação nunca volta sozinha.
void RundownController::startScheduled(RundownItemId id)
{
    const int index = m_rundown.indexOf(id);
    if (index < 0)
        return;
    if (m_rundown.indexOf(m_playback->onAir()) >= index) {
        qCDebug(lcSwitcher) << "Hora marcada do item" << id << "ignorada: a programação já passou dele";
        return;
    }
    qCDebug(lcSwitcher) << "Hora marcada: levando o item" << id << "ao ar";
    take(id);
}

void RundownController::startScheduledBlock(RundownBlockId id)
{
    const int first = m_rundown.blockRange(id).first;
    if (first >= 0)
        startScheduled(m_rundown.items.at(first).id);
}

// Só com o bloco no ar: se o operador já saiu dele, a hora de fim não muda nada.
void RundownController::endScheduledBlock(RundownBlockId id)
{
    const auto [first, last] = m_rundown.blockRange(id);
    const int onAir = m_rundown.indexOf(m_playback->onAir());
    if (first < 0 || onAir < first || onAir > last || last + 1 >= m_rundown.items.size())
        return;
    qCDebug(lcSwitcher) << "Hora de fim do bloco" << id << ": seguindo a programação";
    take(m_rundown.items.at(last + 1).id);
}

void RundownController::airLimitExpired(RundownItemId id)
{
    if (m_playback->onAir() != id || m_playback->next() == NoRundownItem)
        return;
    qCDebug(lcSwitcher) << "Programação: tempo no ar do item" << id << "acabou";
    takeNext();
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

void RundownController::onPlaybackChanged()
{
    updateMarks();
    if (m_committing)
        return;
    const RundownItem *onAir = m_rundown.item(m_playback->onAir());
    m_overlayCues.follow(onAir);
    m_airTimer->follow(onAir);
}

// Depois de toda edição: modelo sincronizado, seleção e marcas revalidadas, avisos.
// selectionChanged sempre: canUngroup depende dos blocos, que podem ter mudado.
// O item no ar pode mudar com a edição (item apagado, preset aberto): overlays e tempo no ar
// só anotam, sem mexer no ar.
void RundownController::commit()
{
    m_model->sync(m_rundown);
    m_selection.keepOnly(m_model->order());
    {
        const QScopedValueRollback guard(m_committing, true);
        m_playback->rundownChanged();
    }
    const RundownItem *onAir = m_rundown.item(m_playback->onAir());
    m_overlayCues.adopt(onAir);
    m_airTimer->adopt(onAir);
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
