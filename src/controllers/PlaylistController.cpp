#include "PlaylistController.h"

#include "InputKind.h"
#include "InputModel.h"
#include "Logging.h"
#include "PlaylistClock.h"
#include "PlaylistModel.h"
#include "RundownTime.h"
#include "SwitcherController.h"

namespace fourclip {

namespace {

constexpr int MsPerSecond = 1000;

} // namespace

PlaylistController::PlaylistController(const InputModel *inputs, SwitcherController *switcher, QObject *parent)
    : QObject(parent)
    , m_inputs(inputs)
    , m_switcher(switcher)
    , m_model(new PlaylistModel(inputs, this))
    , m_itemClock(new PlaylistClock(this))
{
    Q_ASSERT(inputs && switcher);
    connect(m_itemClock, &PlaylistClock::finished, this, &PlaylistController::next);
    m_clock.setInterval(ClockIntervalMs);
    connect(&m_clock, &QTimer::timeout, this, &PlaylistController::clockChanged);
    connect(switcher, &SwitcherController::transitioningChanged, this, &PlaylistController::onTransitioningChanged);
    connect(switcher, &SwitcherController::programIdChanged, this, &PlaylistController::onProgramChanged);
    connect(inputs, &QAbstractItemModel::rowsRemoved, this, &PlaylistController::dropMissingInputs);
    connect(inputs, &QAbstractItemModel::modelReset, this, &PlaylistController::dropMissingInputs);
    for (auto signal : {&PlaylistController::changed, &PlaylistController::positionChanged,
                        &PlaylistController::runningChanged})
        connect(this, signal, this, &PlaylistController::nextChanged);
}

void PlaylistController::reset(const Playlist &playlist)
{
    stop();
    m_playlist = playlist;
    m_playlist.entries.removeIf([this](const PlaylistEntry &entry) { return !m_inputs->contains(entry.input); });
    m_model->setEntries(m_playlist.entries);
    m_removed.reset();
    emit removedChanged();
    emit changed();
}

void PlaylistController::setTransition(const QString &name)
{
    if (m_playlist.transition == name)
        return;
    m_playlist.transition = name;
    emit changed();
}

void PlaylistController::setLoop(bool loop)
{
    if (m_playlist.loop == loop)
        return;
    m_playlist.loop = loop;
    emit changed();
}

int PlaylistController::nextIndex() const
{
    if (!m_running)
        return -1;
    return m_playlist.nextIndex(m_current >= 0 ? m_current : m_resumeAfter);
}

int PlaylistController::remainingMs() const
{
    if (!m_running)
        return -1;
    return m_pending >= 0 ? 0 : m_itemClock->remainingMs();
}

QString PlaylistController::remainingText() const
{
    const int ms = remainingMs();
    // Arredonda para cima: no começo do item aparece o tempo inteiro ("0:10", não "0:09").
    return ms < 0 ? QString() : RundownTime::formatDuration(ms + MsPerSecond - 1);
}

double PlaylistController::progress() const
{
    return m_running && m_current >= 0 ? m_itemClock->progress() : 0.0;
}

bool PlaylistController::isVideo(InputId input) const
{
    const Input *found = m_inputs->find(input);
    return found && found->kind == InputKind::Video;
}

QString PlaylistController::nameAt(int row) const
{
    if (row < 0 || row >= count())
        return {};
    const Input *input = m_inputs->find(m_playlist.entries.at(row).input);
    return input ? input->name : QString();
}

void PlaylistController::addInput(int inputId)
{
    insertInputs({inputId}, count());
}

void PlaylistController::insertInputs(const QVariantList &inputIds, int row)
{
    const int first = row < 0 || row > count() ? count() : row;
    int at = first;
    for (const QVariant &value : inputIds) {
        const InputId input = value.toInt();
        if (!m_inputs->contains(input) || !canAdd())
            continue;
        // Vídeo entra em Auto: fica o tempo dele, sem o operador medir.
        insertEntry(at++, {input, Playlist::DefaultDurationMs, isVideo(input)});
    }
    if (at > first)
        emit changed();
}

void PlaylistController::insertEntry(int row, const PlaylistEntry &entry)
{
    m_playlist.entries.insert(row, entry);
    m_model->insert(row, entry);
    followInsertion(row);
}

// Um item novo antes das posições guardadas empurra cada uma uma casa.
void PlaylistController::followInsertion(int row)
{
    if (m_current >= row)
        setCurrent(m_current + 1);
    if (m_pending >= row)
        ++m_pending;
    if (m_resumeAfter >= row)
        ++m_resumeAfter;
    if (m_resumeTarget >= row)
        ++m_resumeTarget;
}

void PlaylistController::remove(int row)
{
    if (row < 0 || row >= count())
        return;
    m_removed = Removed{m_playlist.entries.at(row), row, row == m_current};
    removeRow(row);
    emit removedChanged();
}

void PlaylistController::removeRow(int row)
{
    m_playlist.entries.removeAt(row);
    m_model->remove(row);
    followRemoval(row);
    if (m_resumeTarget == row)
        m_resumeTarget = -1;
    else if (m_resumeTarget > row)
        --m_resumeTarget;
    emit changed();
}

void PlaylistController::restoreRemoved()
{
    if (!m_removed || !canAdd())
        return;
    const Removed removed = *m_removed;
    m_removed.reset();
    if (m_inputs->contains(removed.entry.input)) {
        const int row = std::min(removed.row, count());
        insertEntry(row, removed.entry);
        // O item no ar que voltou acende de novo, e o tempo dele segue (não recomeça).
        if (removed.wasOnAir && m_running && m_current < 0 && m_airedInput == removed.entry.input) {
            m_resumeAfter = -1;
            setCurrent(row);
        }
    }
    emit removedChanged();
    emit changed();
}

void PlaylistController::followRemoval(int row)
{
    followCurrentRemoval(row);
    if (m_pending > row) {
        --m_pending;
    } else if (m_pending >= count()) {
        // Saiu o último, que era a vez: volta ao primeiro (repetir) ou acaba a Playlist.
        m_pending = m_playlist.nextIndex(count() - 1);
        if (m_pending < 0)
            stop();
    }
    if (m_running && count() == 0)
        stop();
}

// O item no ar que sai deixa a vez para o seguinte quando o tempo dele acabar. Até lá nenhuma
// linha fica acesa (currentIndex -1): o que está no ar não é mais item da lista.
void PlaylistController::followCurrentRemoval(int row)
{
    if (m_current < 0) {
        if (row <= m_resumeAfter)
            --m_resumeAfter;
    } else if (row == m_current) {
        m_resumeAfter = row - 1;
        setCurrent(-1);
    } else if (row < m_current) {
        setCurrent(m_current - 1);
    }
}

void PlaylistController::move(int row, int toRow)
{
    if (row < 0 || toRow < 0 || row >= count() || toRow >= count() || row == toRow)
        return;
    m_playlist.entries.move(row, toRow);
    m_model->move(row, toRow);
    const int current = Playlist::indexAfterMove(m_current, row, toRow);
    m_pending = Playlist::indexAfterMove(m_pending, row, toRow);
    m_resumeTarget = Playlist::indexAfterMove(m_resumeTarget, row, toRow);
    m_resumeAfter = Playlist::indexAfterMove(m_resumeAfter, row, toRow);
    setCurrent(current);
    emit changed();
}

bool PlaylistController::setDuration(int row, const QString &text)
{
    const int ms = Playlist::parseDurationMs(text);
    if (row < 0 || row >= count() || ms < 0)
        return false;
    setDurationMs(row, ms);
    return true;
}

void PlaylistController::setDurationMs(int row, int durationMs)
{
    if (row < 0 || row >= count())
        return;
    // O item no ar continua com o tempo que começou; o novo vale da próxima vez.
    PlaylistEntry &entry = m_playlist.entries[row];
    entry.durationMs = Playlist::clampDuration(durationMs);
    entry.autoDuration = false;
    m_model->setEntry(row, entry);
    emit changed();
}

void PlaylistController::setAuto(int row, bool on)
{
    if (row < 0 || row >= count() || (on && !isVideo(m_playlist.entries.at(row).input)))
        return;
    m_playlist.entries[row].autoDuration = on;
    m_model->setEntry(row, m_playlist.entries.at(row));
    emit changed();
}

void PlaylistController::applyDurationToAll(int row)
{
    if (row < 0 || row >= count())
        return;
    const PlaylistEntry source = m_playlist.entries.at(row);
    for (int i = 0; i < count(); ++i) {
        PlaylistEntry &entry = m_playlist.entries[i];
        entry.durationMs = source.durationMs;
        entry.autoDuration = source.autoDuration && isVideo(entry.input);
        m_model->setEntry(i, entry);
    }
    emit changed();
}

void PlaylistController::start()
{
    startAt(0);
}

void PlaylistController::startAt(int row)
{
    if (row < 0 || row >= count() || !m_switcher)
        return;
    qCDebug(lcSwitcher) << "Playlist: toca a partir do item" << row + 1 << "de" << count();
    m_resumeTarget = -1;
    setPause(Pause::None);
    if (!m_running) {
        m_running = true;
        m_clock.start();
        emit runningChanged();
    }
    goTo(row);
}

void PlaylistController::stop()
{
    if (!m_running)
        return;
    qCDebug(lcSwitcher) << "Playlist: parada";
    m_running = false;
    m_pending = -1;
    m_resumeAfter = -1;
    m_resumeTarget = -1;
    m_airedInput = NoInput;
    m_itemClock->stop();
    m_clock.stop();
    setPause(Pause::None);
    setCurrent(-1);
    emit runningChanged();
    emit clockChanged();
}

void PlaylistController::next()
{
    if (!m_running)
        return;
    const int following = nextIndex();
    if (following < 0) {
        stop();
        return;
    }
    m_resumeTarget = -1;
    setPause(Pause::None);
    goTo(following);
}

void PlaylistController::pause()
{
    if (!m_running || paused())
        return;
    m_itemClock->pause();
    setPause(Pause::Manual);
}

// Pausa à mão continua o tempo do item (ou leva ao ar o que esperava a transição do operador);
// depois de um corte do operador, vai o item que esperava a vez ou o próximo.
void PlaylistController::resume()
{
    if (!paused())
        return;
    if (m_pause == Pause::OperatorCut) {
        const int target = m_resumeTarget;
        m_resumeTarget = -1;
        if (target < 0) {
            next();
            return;
        }
        setPause(Pause::None);
        goTo(target);
        return;
    }
    setPause(Pause::None);
    if (m_pending >= 0 && !m_switcher->transitioning())
        air(m_pending);
    else
        m_itemClock->resume();
    emit clockChanged();
}

void PlaylistController::goTo(int index)
{
    m_itemClock->stop();
    if (m_switcher->transitioning()) {
        m_pending = index;
        emit clockChanged();
        return;
    }
    air(index);
}

void PlaylistController::air(int index)
{
    m_pending = -1;
    m_resumeAfter = -1;
    const PlaylistEntry entry = m_playlist.entries.at(index);
    setCurrent(index);
    m_airedInput = entry.input;
    m_itemClock->start(entry.effectiveDurationMs(m_inputs->mediaDurationMs(entry.input)));
    if (entry.input != m_switcher->programId())
        runTransition(entry.input);
    emit clockChanged();
}

void PlaylistController::runTransition(InputId input)
{
    m_switcher->selectPreview(input);
    if (m_switcher->previewId() != input)
        return;
    const QString &name = m_playlist.transition;
    if (name == Playlist::cutName())
        m_switcher->cut();
    else if (!name.isEmpty() && m_switcher->hasTransition(name))
        m_switcher->runTransition(name);
    else
        m_switcher->quickPlay();
}

void PlaylistController::onTransitioningChanged()
{
    if (!m_running || paused() || m_pending < 0 || m_switcher->transitioning())
        return;
    air(m_pending);
}

// Outro input no program que não é o da Playlist: foi o operador (corte, take, atalho, API).
// Vale também com a Playlist pausada à mão: Retomar depois não pode tirar esse input do ar.
void PlaylistController::onProgramChanged()
{
    const InputId program = m_switcher->programId();
    if (!m_running || m_pause == Pause::OperatorCut || program == NoInput || program == m_airedInput)
        return;
    m_itemClock->pause();
    m_resumeTarget = m_pending;
    m_pending = -1;
    const Input *input = m_inputs->find(program);
    setPause(Pause::OperatorCut, input ? input->name : QString());
    qCDebug(lcSwitcher) << "Playlist: pausada pelo corte do operador para" << program;
}

void PlaylistController::setPause(Pause pause, const QString &cutName)
{
    if (m_pause == pause && m_cutInputName == cutName)
        return;
    m_pause = pause;
    m_cutInputName = cutName;
    emit pausedChanged();
}

void PlaylistController::dropMissingInputs()
{
    for (int row = count() - 1; row >= 0; --row) {
        if (!m_inputs->contains(m_playlist.entries.at(row).input))
            removeRow(row);
    }
}

void PlaylistController::setCurrent(int index)
{
    m_model->setCurrent(index);
    if (m_current == index)
        return;
    m_current = index;
    emit positionChanged();
}

} // namespace fourclip
