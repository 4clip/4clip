#include "ObsRuntime.h"

#include "CefAppSupport.h"
#include "Logging.h"
#include "ObsVideoColor.h"
#include "StreamUrl.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QStringList>

#include <obs.h>
#include <util/base.h>

#include <cmath>
#include <cstdarg>
#include <cstdio>

namespace take {

namespace {

// Mensagens da libobs vão para a categoria take.engine do Qt.
void forwardLog(int level, const char *format, va_list args, void *)
{
    char message[4096];
    std::vsnprintf(message, sizeof(message), format, args);
    // A libobs e o FFmpeg escrevem o endereço inteiro de um stream que não abre (chave do RTMP,
    // token do HLS): só servidor e porta chegam ao log do Take.
    const QString text = StreamUrl::redactAll(QString::fromUtf8(message));

    if (level <= LOG_WARNING)
        qCWarning(lcEngine).noquote() << "[libobs]" << text;
    else if (level <= LOG_INFO)
        qCDebug(lcEngine).noquote() << "[libobs]" << text;
}

// 30 -> 30/1; 29,97 -> 30000/1001 (taxas NTSC)
void fpsFraction(double fps, uint32_t *numerator, uint32_t *denominator)
{
    if (std::abs(fps - std::round(fps)) < 0.001) {
        *numerator = static_cast<uint32_t>(std::lround(fps));
        *denominator = 1;
    } else {
        *numerator = static_cast<uint32_t>(std::lround(fps * 1001.0));
        *denominator = 1001;
    }
}

QStringList allowedPlugins()
{
    return QString::fromLatin1(TAKE_OBS_PLUGINS).split(QLatin1Char(','), Qt::SkipEmptyParts);
}

// O obs-browser passa estes argumentos ao CEF (CefMainArgs). Só o caminho do executável: as
// opções do Qt (-platform, -qwindowgeometry) não são do Chromium.
void passProgramPathToPlugins()
{
    static const QByteArray program = QCoreApplication::applicationFilePath().toUtf8();
    const char *const argv[] = {program.constData()};
    obs_set_cmdline_args(1, argv);
}

} // namespace

ObsRuntime::Paths ObsRuntime::Paths::fromBundle()
{
    const QDir contents(QCoreApplication::applicationDirPath() + QStringLiteral("/.."));
    return {
        contents.absoluteFilePath(QStringLiteral("Frameworks")),
        contents.absoluteFilePath(QStringLiteral("PlugIns")),
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/obs-modules"),
    };
}

ObsRuntime::~ObsRuntime()
{
    if (m_started)
        obs_shutdown();
    base_set_log_handler(nullptr, nullptr);
}

bool ObsRuntime::start(const Paths &paths, const VideoFormat &format, QString *error)
{
    Q_ASSERT(!m_started);
    m_paths = paths;
    base_set_log_handler(forwardLog, nullptr);

    QDir().mkpath(paths.moduleConfig);
    passProgramPathToPlugins();
    if (!obs_startup("pt-BR", paths.moduleConfig.toUtf8().constData(), nullptr)) {
        *error = QCoreApplication::translate("ObsRuntime", "Não foi possível iniciar a libobs.");
        return false;
    }
    m_started = true;

    // Ordem exigida pela libobs: áudio, vídeo, depois os plugins.
    if (!resetAudio(error) || !resetVideo(format, error))
        return false;
    readRenderer();
    CefAppSupport::install();
    loadPlugins();
    qCInfo(lcEngine) << "libobs" << obs_get_version_string() << "iniciada em" << format.label();
    return true;
}

bool ObsRuntime::resetVideo(const VideoFormat &format, QString *error)
{
    const QByteArray graphicsModule = (m_paths.frameworks + QStringLiteral("/libobs-opengl.dylib")).toUtf8();

    obs_video_info video = {};
    video.graphics_module = graphicsModule.constData();
    fpsFraction(format.fps, &video.fps_num, &video.fps_den);
    video.base_width = video.output_width = static_cast<uint32_t>(format.width);
    video.base_height = video.output_height = static_cast<uint32_t>(format.height);
    video.output_format = VIDEO_FORMAT_NV12;
    // NV12 é 8 bits: só espaços SDR (Rec. 709, Rec. 601). HDR pediria P010 e encoders de 10 bits.
    video.colorspace = ObsVideoColor::colorspace(format.color.space);
    video.range = ObsVideoColor::range(format.color.range);
    // Só vale quando a saída tem tamanho diferente da base, e no Take as duas são iguais. A
    // qualidade de redimensionamento do preset age nos itens das cenas (ObsScaleFilter) e, na
    // transmissão em outra resolução, no encoder (ObsEncoderScaling).
    video.scale_type = OBS_SCALE_BICUBIC;
    video.gpu_conversion = true;
    video.adapter = 0;

    const int result = obs_reset_video(&video);
    if (result != OBS_VIDEO_SUCCESS) {
        *error = QCoreApplication::translate("ObsRuntime", "A placa de vídeo não aceitou o formato %1 (código %2).")
                     .arg(format.label())
                     .arg(result);
        return false;
    }
    return true;
}

// O nome vem do driver (glGetString(GL_RENDERER) no libobs-opengl) e precisa do contexto
// gráfico da libobs. Não muda enquanto o processo vive: lido uma vez, ao iniciar.
void ObsRuntime::readRenderer()
{
    obs_enter_graphics();
    const char *renderer = gs_get_renderer();
    m_renderer = renderer ? QString::fromUtf8(renderer).trimmed() : QString();
    obs_leave_graphics();
}

bool ObsRuntime::resetAudio(QString *error)
{
    obs_audio_info audio = {};
    audio.samples_per_sec = uint32_t(m_sampleRate);
    audio.speakers = SPEAKERS_STEREO;
    if (!obs_reset_audio(&audio)) {
        *error = QCoreApplication::translate("ObsRuntime", "Não foi possível iniciar o áudio da libobs.");
        return false;
    }
    return true;
}

void ObsRuntime::loadPlugins()
{
    for (const QString &name : allowedPlugins()) {
        const QString bundle = m_paths.plugins + QLatin1Char('/') + name + QStringLiteral(".plugin/Contents");
        const QByteArray binary = (bundle + QStringLiteral("/MacOS/") + name).toUtf8();
        const QByteArray data = (bundle + QStringLiteral("/Resources")).toUtf8();
        // Plugins opcionais (obs-browser) só vêm nos pacotes que os copiam.
        if (!QFileInfo::exists(QString::fromUtf8(binary))) {
            qCDebug(lcEngine) << "Plugin fora do pacote:" << name;
            continue;
        }

        obs_module_t *module = nullptr;
        const int result = obs_open_module(&module, binary.constData(), data.constData());
        if (result != MODULE_SUCCESS || !obs_init_module(module)) {
            qCWarning(lcEngine) << "Plugin não carregou:" << name << "código" << result;
            continue;
        }
        qCDebug(lcEngine) << "Plugin carregado:" << name;
    }
    obs_post_load_modules();
}

} // namespace take
