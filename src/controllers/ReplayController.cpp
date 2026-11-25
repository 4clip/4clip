#include "ReplayController.h"

#include "Logging.h"
#include "RecordingController.h"
#include "TrainingMode.h"

#include <QFileInfo>

namespace fourclip {

ReplayController::ReplayController(Engine *engine, RecordingController *recording, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_recording(recording)
    , m_megabytes(recording->settings().replayMegabytes())
{
    Q_ASSERT(engine && recording);
    connect(engine, &Engine::replayBufferStateChanged, this, &ReplayController::applyState);
    connect(engine, &Engine::replaySaved, this, &ReplayController::reportSaved);
    connect(engine, &Engine::replayFailed, this, &ReplayController::reportSaveFailed);
    // Abrir um projeto (reset) e mudar a opção, a duração ou a qualidade passam por aqui.
    connect(recording, &RecordingController::changed, this, &ReplayController::settingsChanged);
    sync();
}

ReplayController::Request ReplayController::wanted() const
{
    return {m_recording->settings().multiCorder.replaySeconds, m_recording->programEncoding()};
}

void ReplayController::setTrainingMode(TrainingMode *training)
{
    // Trocar de modo (ou tirar, com nullptr) não deixa a ligação antiga para trás.
    if (m_training)
        m_training->disconnect(this);
    m_training = training;
    if (training)
        connect(training, &TrainingMode::activeChanged, this, &ReplayController::sync);
    sync();
}

void ReplayController::settingsChanged()
{
    const int megabytes = m_recording->settings().replayMegabytes();
    if (megabytes != m_megabytes) {
        m_megabytes = megabytes;
        emit changed();
    }
    sync();
}

// Desligado pedido: para. Ligado: começa; já rodando com outra duração ou qualidade: para e
// recomeça quando o motor confirmar a parada (applyState).
void ReplayController::sync()
{
    if (!m_recording->settings().multiCorder.replayEnabled || inTraining(m_training)) {
        m_refused.reset();
        if (m_state == State::Starting || m_state == State::Running)
            stopBuffer();
        return;
    }
    if (m_state == State::Off && m_refused != wanted())
        startBuffer();
    else if ((m_state == State::Starting || m_state == State::Running) && m_running != wanted())
        stopBuffer();
}

void ReplayController::startBuffer()
{
    m_running = wanted();
    m_refused.reset();
    m_state = State::Starting;
    qCInfo(lcOutput) << "Replay: guardando" << m_running.seconds << "s";
    m_engine->startReplayBuffer(m_running.seconds, m_running.encoding);
}

void ReplayController::stopBuffer()
{
    m_state = State::Stopping;
    m_engine->stopReplayBuffer();
}

void ReplayController::applyState(bool active)
{
    if (active && m_state == State::Stopping)
        return; // confirmação atrasada do início: a parada pedida ainda vem
    const bool wasActive = this->active();
    const State previous = m_state;
    m_state = active ? State::Running : State::Off;
    if (!active) {
        m_saving = false;
        if (previous == State::Starting)
            m_refused = m_running;
    }
    if (wasActive != this->active())
        emit activeChanged();
    // Só religa depois de uma parada pedida aqui: um motor que recusa ou cai não entra em laço.
    if (!active && previous == State::Stopping)
        sync();
}

bool ReplayController::save()
{
    if (refusedByTraining(m_training))
        return false;
    if (!active()) {
        emit failed(tr("O replay está desligado. Ligue em Configurações › Gravação."));
        return false;
    }
    if (m_saving) {
        emit failed(tr("Aguarde: o replay anterior ainda está sendo salvo."));
        return false;
    }
    QString error;
    const QString path = m_recording->filePath(
        RecordingSettings::FileNaming::replay(m_recording->presetName()), &error);
    if (path.isEmpty()) {
        emit failed(error);
        return false;
    }
    qCInfo(lcOutput) << "Replay: salvando em" << path;
    m_saving = true;
    m_engine->saveReplay(path);
    return true;
}

void ReplayController::reportSaved(const QString &path)
{
    m_saving = false;
    emit saved(tr("Replay salvo: %1").arg(QFileInfo(path).fileName()));
    m_recording->refresh(); // "Gravações recentes" lê a pasta
}

void ReplayController::reportSaveFailed(const QString &reason)
{
    m_saving = false;
    emit failed(tr("O replay não foi salvo: %1").arg(reason));
}

} // namespace fourclip
