#include "ObsPerformanceTest.h"

#include "Logging.h"
#include "ObsBenchScene.h"
#include "ObsEncoders.h"

#include <QImage>
#include <QLinearGradient>
#include <QPainter>

#include <cmath>

namespace fourclip {

namespace {

constexpr int MinimumSeconds = 1;
const QSize ImageSize(1920, 1080);
constexpr int Circles = 24;

// Imagem de teste: degradê e círculos, com detalhe para o encoder ter trabalho.
QString writeTestImage(const QTemporaryDir &dir)
{
    QImage image(ImageSize, QImage::Format_ARGB32);
    QPainter painter(&image);
    QLinearGradient gradient(0, 0, ImageSize.width(), ImageSize.height());
    gradient.setColorAt(0.0, QColor(20, 40, 90));
    gradient.setColorAt(1.0, QColor(200, 120, 40));
    painter.fillRect(image.rect(), gradient);
    for (int i = 0; i < Circles; ++i) {
        painter.setBrush(QColor::fromHsv(i * 360 / Circles, 180, 230, 160));
        painter.drawEllipse(QPoint(i * ImageSize.width() / Circles, (i * 7 % Circles) * ImageSize.height() / Circles),
                            90, 90);
    }
    painter.end();
    const QString path = dir.filePath(QStringLiteral("teste.png"));
    return image.save(path) ? path : QString();
}

} // namespace

// Um formato em teste. A ordem dos membros é a de criação; o destrutor solta ao contrário: a
// saída (parada na hora), o encoder e só então o canvas (que leva o vídeo do encoder).
struct ObsPerformanceTest::Stage
{
    std::unique_ptr<ObsBenchScene> scene;
    OBSEncoderAutoRelease video;
    OBSEncoderAutoRelease audio;
    OBSOutputAutoRelease output;

    // O encoder rodou até aqui. A saída pode parar sozinha logo depois de começar (o muxer recusa
    // o codec, o encoder de hardware não abre a sessão em 4K): aí a medida foi só do render.
    bool encoding() const
    {
        if (output && obs_output_active(output))
            return true;
        const char *error = output ? obs_output_get_last_error(output) : nullptr;
        qCWarning(lcEngine) << "Teste de desempenho: o encoder não ficou ligado" << (error ? error : "");
        return false;
    }

    ~Stage()
    {
        if (output && obs_output_active(output))
            obs_output_force_stop(output);
        output = nullptr;
        audio = nullptr;
        video = nullptr;
        scene.reset();
    }
};

ObsPerformanceTest::Callbacks ObsPerformanceTest::reportingTo(Engine *engine)
{
    return {[engine](int index, double fraction, int secondsLeft) {
                emit engine->performanceTestProgress(index, fraction, secondsLeft);
            },
            [engine](const FormatMeasurement &measurement) { emit engine->performanceTestMeasured(measurement); },
            [engine](bool completed) { emit engine->performanceTestFinished(completed); },
            [engine](const QString &reason) { emit engine->errorOccurred(reason); }};
}

ObsPerformanceTest::ObsPerformanceTest(Callbacks callbacks, QObject *parent)
    : QObject(parent)
    , m_callbacks(std::move(callbacks))
{
    m_timer.setInterval(TickMs);
    connect(&m_timer, &QTimer::timeout, this, &ObsPerformanceTest::tick);
}

ObsPerformanceTest::~ObsPerformanceTest()
{
    m_stage.reset();
    m_meter.end();
}

void ObsPerformanceTest::start(const PerformanceTestRequest &request)
{
    if (running())
        return;
    m_request = request;
    m_request.secondsPerFormat = std::max(MinimumSeconds, request.secondsPerFormat);
    m_files = std::make_unique<QTemporaryDir>();
    m_image = m_files->isValid() ? writeTestImage(*m_files) : QString();
    if (m_request.formats.isEmpty() || m_image.isEmpty()) {
        fail(tr("Não foi possível preparar o teste de desempenho (pasta temporária)."));
        return;
    }
    m_index = -1;
    m_measuring = false;
    m_meter.begin();
    m_clock.start();
    m_timer.start();
    qCInfo(lcEngine) << "Teste de desempenho na libobs:" << m_request.formats.size() << "formatos";
    reportProgress(0);
}

void ObsPerformanceTest::cancel()
{
    if (running())
        finish(false);
}

void ObsPerformanceTest::tick()
{
    const qint64 now = m_clock.elapsed();
    if (m_stage)
        m_stage->scene->animate(double(now) / MsPerSecond);
    if (m_index < 0) {
        if (now >= BaselineMs) {
            m_meter.markBaseline();
            beginFormat(0);
        }
    } else if (!m_measuring && now >= measureStartMs(m_index)) {
        m_measuring = true;
        m_meter.beginWindow(m_stage->scene->video(), m_stage->scene->gpu());
    } else if (m_measuring) {
        m_meter.sample();
        if (now >= formatStartMs(m_index + 1))
            endFormat();
    }
    if (running())
        reportProgress(now);
}

void ObsPerformanceTest::beginFormat(int index)
{
    m_index = index;
    m_measuring = false;
    QString error;
    m_stage = makeStage(m_request.formats.at(index), &error);
    if (!m_stage)
        fail(error);
}

void ObsPerformanceTest::endFormat()
{
    const FormatMeasurement measurement = m_meter.finish(m_request.formats.at(m_index), m_stage->encoding());
    m_stage.reset();
    m_callbacks.measured(measurement);
    if (m_index + 1 < m_request.formats.size()) {
        beginFormat(m_index + 1);
        return;
    }
    reportProgress(totalMs());
    finish(true);
}

std::unique_ptr<ObsPerformanceTest::Stage> ObsPerformanceTest::makeStage(const VideoFormat &format, QString *error)
{
    auto stage = std::make_unique<Stage>();
    stage->scene = std::make_unique<ObsBenchScene>(format, m_image);
    if (!stage->scene->isValid()) {
        *error = tr("Não foi possível criar o vídeo do teste em %1.").arg(FormatMeasurement::formatName(format));
        return nullptr;
    }
    if (!attachEncoder(*stage, format))
        qCWarning(lcEngine) << "Teste de desempenho sem encoder em" << format.label() << ": mede só o render";
    return stage;
}

// O encoder da gravação ligado ao vídeo do teste, gravando num arquivo temporário: sem uma saída
// ativa a libobs não liga o encoder. Se não der (sem encoder ou sem o obs-ffmpeg-mux), o teste
// segue medindo só o render.
bool ObsPerformanceTest::attachEncoder(Stage &stage, const VideoFormat &format)
{
    stage.video = ObsEncoders::createVideo(m_request.encoding, "4clip · teste vídeo", stage.scene->video());
    // Fora do Master do 4clip de propósito: o teste mede o encoder, não o limiter.
    stage.audio = ObsEncoders::createAudio(m_request.encoding.audioKbps, m_request.encoding.audioMix,
                                           "4clip · teste áudio", nullptr);
    if (!stage.video || !stage.audio)
        return false;
    OBSDataAutoRelease settings = obs_data_create();
    // MOV aceita H.264, HEVC e ProRes (o MP4 não aceita ProRes: o muxer pararia no cabeçalho).
    const QString path = m_files->filePath(QStringLiteral("teste-%1.mov").arg(format.label()));
    obs_data_set_string(settings, "path", path.toUtf8().constData());
    stage.output = obs_output_create("ffmpeg_muxer", "4clip · teste de desempenho", settings, nullptr);
    if (!stage.output)
        return false;
    obs_output_set_video_encoder(stage.output, stage.video);
    obs_output_set_audio_encoder(stage.output, stage.audio, 0);
    return obs_output_start(stage.output);
}

qint64 ObsPerformanceTest::measureStartMs(int index) const
{
    return formatStartMs(index) + qint64(std::lround(double(formatMs()) * WarmupShare));
}

void ObsPerformanceTest::reportProgress(qint64 elapsedMs)
{
    const qint64 total = totalMs();
    const qint64 done = std::min(elapsedMs, total);
    const int secondsLeft = int(std::ceil(double(total - done) / MsPerSecond));
    m_callbacks.progress(std::max(0, m_index), double(done) / double(total), secondsLeft);
}

void ObsPerformanceTest::finish(bool completed)
{
    m_timer.stop();
    m_stage.reset();
    m_meter.end();
    m_files.reset(); // apaga os arquivos temporários
    m_index = -1;
    m_measuring = false;
    qCInfo(lcEngine) << "Teste de desempenho na libobs" << (completed ? "concluído" : "interrompido");
    m_callbacks.finished(completed);
}

void ObsPerformanceTest::fail(const QString &reason)
{
    m_callbacks.failed(reason);
    finish(false);
}

} // namespace fourclip
