#include "SimulatedEngine.h"

#include "Logging.h"
#include "MediaItem.h"
#include "SimulatedDraftFrame.h"
#include "SlideDeck.h"

#include <QPainter>
#include <QRandomGenerator>
#include <QTimer>

#include <algorithm>

namespace fourclip {

namespace {

constexpr int TransitionFrameMs = 16;
constexpr int StatsIntervalMs = 1000;
constexpr int MeterIntervalMs = 50;
constexpr double SilenceDb = -60.0;
const QSize DraftFrameSize(640, 360);

// Quadro cru do conta-gotas: verde de chroma com uma pessoa (cabeça e ombros) no meio.
QImage greenScreenFrame()
{
    const QColor studioGreen(0x1F, 0xA3, 0x4A);
    const QColor person(0x3A, 0x3F, 0x4A);
    const QRectF frame(QPointF(0, 0), QSizeF(DraftFrameSize));
    QImage image(DraftFrameSize, QImage::Format_RGB32);
    image.fill(studioGreen);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(person);
    const double head = frame.height() / 6;
    painter.drawEllipse(QPointF(frame.center().x(), frame.height() * 0.4), head, head);
    painter.drawRoundedRect(QRectF(frame.width() * 0.34, frame.height() * 0.6, frame.width() * 0.32, frame.height() * 0.4),
                            head, head);
    return image;
}

double randomBetween(double low, double high)
{
    return low + QRandomGenerator::global()->generateDouble() * (high - low);
}

} // namespace

SimulatedEngine::SimulatedEngine(QObject *parent)
    : Engine(parent)
{
    m_transitionTimer.setInterval(TransitionFrameMs);
    connect(&m_transitionTimer, &QTimer::timeout, this, &SimulatedEngine::tickTransition);

    m_statsTimer.setInterval(StatsIntervalMs);
    connect(&m_statsTimer, &QTimer::timeout, this, &SimulatedEngine::tickStats);
    m_statsTimer.start();

    m_audioTimer.setInterval(MeterIntervalMs);
    connect(&m_audioTimer, &QTimer::timeout, this, &SimulatedEngine::tickAudio);
    m_audioTimer.start();

    connect(m_signals, &SimulatedSignals::changed, this, &Engine::inputSignalChanged);

    // Primeira leitura logo na abertura, sem esperar o primeiro intervalo.
    QTimer::singleShot(0, this, &SimulatedEngine::tickStats);
}

QString SimulatedEngine::name() const
{
    return tr("Simulado");
}

// Sem vídeo de verdade, nenhuma placa trabalha: a tela de Vídeo mostra que é simulado.
QString SimulatedEngine::gpuName() const
{
    return tr("Simulado");
}

void SimulatedEngine::loadProject(const Project &project)
{
    if (!m_isoInputs.isEmpty())
        stopIsoRecording(); // como na libobs: os ISOs gravam cenas do preset anterior
    m_meters.clear();
    for (const AudioChannel &channel : project.audioChannels)
        m_meters.append({SilenceDb, SilenceDb, channel.muted});
    m_sequences.clear();
    m_signals->clear();
    m_inputMeters.clear();
    for (const Input &input : project.inputs)
        track(input);
    qCInfo(lcEngine) << "Projeto carregado no motor simulado:" << project.name << project.inputs.size() << "inputs";
}

void SimulatedEngine::track(const Input &input)
{
    trackSequence(input);
    m_signals->track(input.id, input);
    m_inputMeters.track(input);
}

void SimulatedEngine::trackSequence(const Input &input)
{
    int count = 0;
    if (input.kind == InputKind::List)
        count = int(MediaItem::fromSettings(input.settings.value(QStringLiteral("items")).toList()).size());
    else if (input.kind == InputKind::Slides)
        count = SlideDeck::pageCount(input.settings.value(QStringLiteral("file")).toString());
    else
        return;

    SequenceCursor cursor;
    cursor.reset(count, input.settings.value(QStringLiteral("loop")).toBool());
    m_sequences.insert(input.id, cursor);
    emit sequencePositionChanged(input.id, cursor.position(), cursor.count());
}

void SimulatedEngine::stepSequence(InputId input, int delta)
{
    const auto it = m_sequences.find(input);
    if (it == m_sequences.end() || !it->step(delta))
        return;
    emit sequencePositionChanged(input, it->position(), it->count());
}

QList<DeviceInfo> SimulatedEngine::devices(InputKind::Value kind) const
{
    // Dispositivos de exemplo, para a interface ser usada e testada sem hardware.
    switch (kind) {
    case InputKind::Camera:
        return {{QStringLiteral("sim-cam-1"), tr("Câmera simulada 1")},
                {QStringLiteral("sim-cam-2"), tr("Câmera simulada 2")}};
    case InputKind::Screen:
        return {{QStringLiteral("sim-screen-1"), tr("Tela simulada (1920×1080)")}};
    default:
        return {};
    }
}

// As câmeras simuladas aceitam as resoluções de uma webcam HD comum.
QStringList SimulatedEngine::cameraResolutions(const QString &device) const
{
    if (!device.startsWith(QLatin1String("sim-cam-")))
        return {};
    return {QStringLiteral("1920x1080"), QStringLiteral("1280x720"), QStringLiteral("640x480")};
}

QList<DeviceInfo> SimulatedEngine::audioOutputDevices() const
{
    return {{QStringLiteral("sim-speakers"), tr("Alto-falantes simulados")},
            {QStringLiteral("sim-headphones"), tr("Fones simulados")}};
}

// Sem vídeo de verdade: o Stinger anima pelo tempo configurado, como os outros tipos.
void SimulatedEngine::startTransition(const TransitionSpec &spec)
{
    m_transitionTimer.stop();

    const int durationMs = spec.durationMs;
    if (spec.kind == TransitionKind::Cut || durationMs <= 0) {
        emit transitionProgress(1.0);
        emit transitionFinished();
        return;
    }

    m_transitionMs = durationMs;
    m_transitionClock.start();
    m_transitionTimer.start();
    emit transitionProgress(0.0);
}

void SimulatedEngine::setTransitionPosition(const TransitionSpec &, double position)
{
    m_transitionTimer.stop();
    emit transitionProgress(std::clamp(position, 0.0, 1.0));
}

void SimulatedEngine::preloadStingers(const QList<StingerSettings> &stingers)
{
    qCDebug(lcEngine) << "Stingers para pré-carregar no motor simulado:" << stingers.size();
}

void SimulatedEngine::setAudioMuted(int channel, bool muted)
{
    if (channel >= 0 && channel < m_meters.size())
        m_meters[channel].muted = muted;
}

void SimulatedEngine::tickTransition()
{
    const double position = std::min(1.0, double(m_transitionClock.elapsed()) / double(m_transitionMs));
    emit transitionProgress(position);

    if (position >= 1.0) {
        m_transitionTimer.stop();
        emit transitionFinished();
    }
}

void SimulatedEngine::tickStats()
{
    emit statsUpdated(30.0, randomBetween(2.8, 4.2), randomBetween(10.0, 18.0), randomBetween(18.0, 26.0));
}

void SimulatedEngine::tickAudio()
{
    for (int channel = 0; channel < m_meters.size(); ++channel) {
        Meter &meter = m_meters[channel];
        // Passeio aleatório suave entre -36 e -4 dBFS, como fala ou música.
        // Canal mudo continua medindo (como no vMix); a interface só esmaece.
        meter.left += (randomBetween(-36.0, -4.0) - meter.left) * 0.35;
        meter.right += (randomBetween(-36.0, -4.0) - meter.right) * 0.35;
        emit audioLevels(channel, meter.left, meter.right);
    }
    if (!m_inputMeters.isEmpty())
        emit inputAudioLevels(m_inputMeters.tick());
}

bool SimulatedEngine::supportsEngineOutput(EngineOutputKind kind) const
{
    if (kind == EngineOutputKind::Ndi)
        return m_ndiRuntime == RuntimeState::Ready;
    return kind != EngineOutputKind::Sdi;
}

void SimulatedEngine::startEngineOutput(int slot, const EngineOutputRequest &request)
{
    const bool supported = supportsEngineOutput(request.kind);
    // Na fila, como um motor de verdade: o pedido termina antes da confirmação chegar.
    QMetaObject::invokeMethod(
        this, [this, slot, supported] { emit engineOutputStateChanged(slot, supported); }, Qt::QueuedConnection);
}

void SimulatedEngine::stopEngineOutput(int slot)
{
    QMetaObject::invokeMethod(
        this, [this, slot] { emit engineOutputStateChanged(slot, false); }, Qt::QueuedConnection);
}

void SimulatedEngine::setNdiDiscovery(bool on)
{
    m_ndiDiscovery = on && m_ndiRuntime == RuntimeState::Ready;
    if (!m_ndiDiscovery)
        return;
    QMetaObject::invokeMethod(
        this,
        [this] {
            if (!m_ndiDiscovery)
                return;
            const NdiSourceList sources{
                {QStringLiteral("SALA-2 (4clip 1)"), QStringLiteral("192.168.0.21:5961")},
                {QStringLiteral("NOTEBOOK-MIDIA (Letras)"), QStringLiteral("192.168.0.34:5962")},
            };
            emit ndiSourcesChanged(sources);
        },
        Qt::QueuedConnection);
}

void SimulatedEngine::removeInput(InputId input)
{
    m_sequences.remove(input);
    m_signals->forget(input);
    m_inputMeters.forget(input);
    if (!m_isoInputs.removeOne(input))
        return;
    emit isoRecordingFailed(input, tr("o input foi apagado"));
    if (m_isoInputs.isEmpty())
        emit isoRecordingStateChanged(false);
}

void SimulatedEngine::setRecording(bool on)
{
    const bool closing = m_recording && !on;
    m_recording = on;
    if (closing && !m_recordingPath.isEmpty())
        emit recordingFileClosed(m_recordingPath);
    emit recordingStateChanged(on);
}

void SimulatedEngine::startIsoRecording(const QList<IsoTarget> &targets, const OutputEncoding &)
{
    m_isoInputs.clear();
    for (const IsoTarget &target : targets)
        m_isoInputs.append(target.input);
    emit isoRecordingStateChanged(!m_isoInputs.isEmpty());
}

void SimulatedEngine::stopIsoRecording()
{
    m_isoInputs.clear();
    emit isoRecordingStateChanged(false);
}

void SimulatedEngine::setReplayBuffer(bool on)
{
    m_replayBuffer = on;
    emit replayBufferStateChanged(on);
}

void SimulatedEngine::setDraftPreview(const Input &draft)
{
    m_draftFrame = SimulatedDraftFrame::render(draft, DraftFrameSize);
    emit thumbnailReady(DraftThumbnailKey, m_draftFrame);
    m_signals->track(DraftThumbnailKey, draft);
}

void SimulatedEngine::requestInputFrame(InputId input)
{
    QTimer::singleShot(0, this, [this, input] { emit inputFrameReady(input, greenScreenFrame()); });
}

void SimulatedEngine::clearDraftPreview()
{
    m_signals->forget(DraftThumbnailKey);
    m_draftFrame = {};
    emit thumbnailReady(DraftThumbnailKey, m_draftFrame);
}

// Uma view da prévia que aparece depois do quadro pronto recebe o último na hora.
void SimulatedEngine::setThumbnailKeys(const QList<int> &keys)
{
    if (keys.contains(DraftThumbnailKey) && !m_draftFrame.isNull())
        emit thumbnailReady(DraftThumbnailKey, m_draftFrame);
}

void SimulatedEngine::saveReplay(const QString &path)
{
    if (m_replayBuffer)
        emit replaySaved(path);
    else
        emit replayFailed(tr("O replay está desligado."));
}

void SimulatedEngine::browserMouseMove(const DisplayTarget &page, const PagePointer &pointer)
{
    qCDebug(lcEngine) << "Página" << page.input << "mouse em" << pointer.position;
}

void SimulatedEngine::browserMouseLeave(const DisplayTarget &page)
{
    qCDebug(lcEngine) << "Página" << page.input << "mouse saiu";
}

void SimulatedEngine::browserMouseClick(const DisplayTarget &page, const PagePointer &pointer, const PageClick &click)
{
    qCDebug(lcEngine) << "Página" << page.input << "botão" << click.button << (click.released ? "solto" : "apertado")
                      << "em" << pointer.position;
}

void SimulatedEngine::browserMouseWheel(const DisplayTarget &page, const PagePointer &pointer, QPoint delta)
{
    qCDebug(lcEngine) << "Página" << page.input << "roda" << delta << "em" << pointer.position;
}

void SimulatedEngine::browserKey(const DisplayTarget &page, const PageKey &key)
{
    qCDebug(lcEngine) << "Página" << page.input << "tecla" << Qt::hex << key.key << (key.released ? "solta" : "apertada");
}

void SimulatedEngine::browserFocus(const DisplayTarget &page, bool focused)
{
    qCDebug(lcEngine) << "Página" << page.input << (focused ? "com foco" : "sem foco");
}

} // namespace fourclip
