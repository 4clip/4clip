#include "PlaylistController.h"

#include "InputModel.h"
#include "Logging.h"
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
{
    Q_ASSERT(inputs && switcher);
    m_itemTimer.setSingleShot(true);
    m_itemTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_itemTimer, &QTimer::timeout, this, &PlaylistController::next);
    m_clock.setInterval(ClockIntervalMs);
    connect(&m_clock, &QTimer::timeout, this, &PlaylistController::clockChanged);
    connect(switcher, &SwitcherController::transitioningChanged, this, &PlaylistController::onTransitioningChanged);
    connect(inputs, &QAbstractItemModel::rowsRemoved, this, &PlaylistController::dropMissingInputs);
    connect(inputs, &QAbstractItemModel::modelReset, this, &PlaylistController::dropMissingInputs);
}

void PlaylistController::reset(const Playlist &playlist)
{
    stop();
    m_playlist = playlist;
    m_playlist.entries.removeIf([this](const PlaylistEntry &entry) { return !m_inputs->contains(entry.input); });
    m_model->setEntries(m_playlist.entries);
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

int PlaylistController::remainingMs() const
{
    if (!m_running)
        return -1;
    if (m_pending >= 0)
        return 0;
    return m_itemTimer.isActive() ? m_itemTimer.remainingTime() : 0;
}

QString PlaylistController::remainingText() const
{
    const int ms = remainingMs();
    // Arredonda para cima: no começo do item aparece o tempo inteiro ("0:10", não "0:09").
    return ms < 0 ? QString() : RundownTime::formatDuration(ms + MsPerSecond - 1);
}

void PlaylistController::addInput(int inputId)
{
    if (!m_inputs->contains(inputId) || !canAdd())
        return;
    const PlaylistEntry entry{inputId, Playlist::DefaultDurationMs};
    m_playlist.entries.append(entry);
    m_model->append(entry);
    emit changed();
}

void PlaylistController::remove(int row)
{
    if (row < 0 || row >= count())
        return;
    m_playlist.entries.removeAt(row);
    m_model->remove(row);
    followRemoval(row);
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
        --m_current;
        emit positionChanged();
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
    m_resumeAfter = Playlist::indexAfterMove(m_resumeAfter, row, toRow);
    if (current != m_current) {
        m_current = current;
        emit positionChanged();
    }
    emit changed();
}

bool PlaylistController::setDuration(int row, const QString &text)
{
    const int ms = Playlist::parseDurationMs(text);
    if (row < 0 || row >= count() || ms < 0)
        return false;
    // O item no ar continua com o tempo que começou; o novo vale da próxima vez.
    m_playlist.entries[row].durationMs = ms;
    m_model->setDuration(row, ms);
    emit changed();
    return true;
}

void PlaylistController::start()
{
    if (m_playlist.entries.isEmpty() || !m_switcher)
        return;
    qCDebug(lcSwitcher) << "Playlist: início com" << count() << "itens";
    if (!m_running) {
        m_running = true;
        m_clock.start();
        emit runningChanged();
    }
    goTo(0);
}

void PlaylistController::stop()
{
    if (!m_running)
        return;
    qCDebug(lcSwitcher) << "Playlist: parada";
    m_running = false;
    m_pending = -1;
    m_resumeAfter = -1;
    m_itemTimer.stop();
    m_clock.stop();
    setCurrent(-1);
    emit runningChanged();
    emit clockChanged();
}

void PlaylistController::next()
{
    if (!m_running)
        return;
    const int following = m_playlist.nextIndex(m_current >= 0 ? m_current : m_resumeAfter);
    if (following < 0) {
        stop();
        return;
    }
    goTo(following);
}

void PlaylistController::goTo(int index)
{
    m_itemTimer.stop();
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
    m_itemTimer.start(entry.durationMs);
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
    if (!m_running || m_pending < 0 || m_switcher->transitioning())
        return;
    air(m_pending);
}

void PlaylistController::dropMissingInputs()
{
    for (int row = count() - 1; row >= 0; --row) {
        if (!m_inputs->contains(m_playlist.entries.at(row).input))
            remove(row);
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
