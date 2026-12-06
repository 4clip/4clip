#include "ObsSourceFactory.h"

#include "BrowserUrl.h"
#include "CameraResolution.h"
#include "ObsPlatform.h"
#include "ObsPlatformNames.h"
#include "PlatformDevices.h"
#include "ObsBrowserSource.h"
#include "NdiSource.h"
#include "ObsCameraTypes.h"
#include "ObsNdiSource.h"
#include "ObsStreamSource.h"
#include "StreamSource.h"
#include "StreamUrl.h"

#include "Logging.h"

#include <QCoreApplication>

#include <utility>

namespace fourclip {

namespace {

const QColor SlideBackground(0x0F, 0x1A, 0x2E);
const QColor PlaceholderBackground(0x15, 0x17, 0x1C);
const QColor PlaceholderText(0x9B, 0xA1, 0xAC);
constexpr int SlideTextSize = 72;
// Lower third (mockup AddTitle): faixa na cor principal padrão, texto branco. Tamanhos em
// frações da altura do quadro, para valer em 720p e em 4K.
const QColor LowerThirdBackground(0x3B, 0x6F, 0xE0);
constexpr double LowerThirdPaddingX = 0.02;
constexpr double LowerThirdPaddingY = 0.018;
constexpr double LowerThirdTitleSize = 0.05;
constexpr double LowerThirdBodySize = 0.034;
constexpr int PlaceholderTextSize = 48;
constexpr int CornerLabelSize = 28;

// A libobs guarda cores como 0xAABBGGRR.
long long obsColor(QColor color)
{
    return (static_cast<long long>(color.alpha()) << 24) | (static_cast<long long>(color.blue()) << 16)
        | (static_cast<long long>(color.green()) << 8) | static_cast<long long>(color.red());
}

QByteArray utf8(const QString &text)
{
    return text.toUtf8();
}

} // namespace

ObsSourceFactory::ObsSourceFactory()
{
    const char *type = nullptr;
    for (size_t index = 0; obs_enum_input_types(index, &type); ++index)
        m_inputTypes.append(QString::fromUtf8(type));
}

std::vector<ObsLayer> ObsSourceFactory::layersFor(const Input &input, const VideoFormat &format) const
{
    if (input.kind == InputKind::Camera)
        return cameraLayers(input, format);
    if (InputKind::isTextBased(input.kind))
        return slideLayers(input, format);

    switch (input.kind) {
    case InputKind::List:
    case InputKind::Slides:
        // Só o fundo: os itens são desenhados pelo ObsSequencePlayer da cena.
        return backgroundLayers(input, format);
    case InputKind::Screen: return screenLayers(input, format);
    case InputKind::Image: return imageLayers(input);
    case InputKind::Plugin: return pluginLayers(input);
    case InputKind::Video: return videoLayers(input, format);
    case InputKind::Stream: return streamLayers(input, format);
    case InputKind::Network: return networkLayers(input, format);
    case InputKind::Browser: return browserLayers(input, format);
    default:
        return placeholderLayers(input, QCoreApplication::translate("ObsSourceFactory", "arquivo ainda não escolhido"),
                                 format);
    }
}

OBSSourceAutoRelease ObsSourceFactory::solidColor(const QString &name, QColor color, const VideoFormat &format) const
{
    const QString type = firstAvailable({"color_source_v3", "color_source_v2", "color_source"});
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_int(settings, "color", obsColor(color));
    obs_data_set_int(settings, "width", format.width);
    obs_data_set_int(settings, "height", format.height);
    return obs_source_create_private(utf8(type).constData(), utf8(name).constData(), settings);
}

void ObsSourceFactory::recolor(obs_source_t *source, QColor color)
{
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_int(settings, "color", obsColor(color));
    obs_source_update(source, settings);
}

QString ObsSourceFactory::firstAvailable(std::initializer_list<const char *> candidates) const
{
    return firstAvailable(std::span<const char *const>(candidates.begin(), candidates.size()));
}

QString ObsSourceFactory::firstAvailable(std::span<const char *const> candidates) const
{
    for (const char *candidate : candidates) {
        const QString type = QString::fromLatin1(candidate);
        if (m_inputTypes.contains(type))
            return type;
    }
    qCWarning(lcEngine) << "Nenhum tipo de fonte disponível entre"
                        << QList<const char *>(candidates.begin(), candidates.end());
    return {};
}

std::vector<ObsLayer> ObsSourceFactory::cameraLayers(const Input &input, const VideoFormat &format) const
{
    QString device = input.settings.value(QStringLiteral("device")).toString();
    const QString type = firstAvailable(ObsCameraTypes::Preferred);
    if (device == QLatin1String("default"))
        device = PlatformDevices::defaultCameraId();

    qCInfo(lcEngine) << "Câmera" << input.name << "tipo" << type << "dispositivo" << (device.isEmpty() ? QStringLiteral("(nenhum)") : device);
    if (device.isEmpty() || type.isEmpty())
        return placeholderLayers(input, QCoreApplication::translate("ObsSourceFactory", "sem câmera configurada"),
                                 format);

    std::vector<ObsLayer> layers;
    layers.push_back({solidColor(input.name + QStringLiteral(" · fundo"), Qt::black, format), LayerFit::Fill});
    layers.push_back(framed(camera(input, device), input));
    return layers;
}

std::vector<ObsLayer> ObsSourceFactory::slideLayers(const Input &input, const VideoFormat &format) const
{
    if (input.slide.layout == SlideLayout::LowerThird)
        return lowerThirdLayers(input, format);
    const QString content = input.slide.title + QStringLiteral("\n\n") + input.slide.body;
    std::vector<ObsLayer> layers;
    layers.push_back({solidColor(input.name + QStringLiteral(" · fundo"), SlideBackground, format), LayerFit::Fill});
    layers.push_back({text(input.name, content, SlideTextSize, Qt::white), LayerFit::Contain});
    return layers;
}

// Só a faixa embaixo, sem fundo no resto: o lower third vai por cima da câmera (overlay).
// Título na metade de cima da faixa e texto na de baixo; sem texto, o título ocupa a faixa toda.
std::vector<ObsLayer> ObsSourceFactory::lowerThirdLayers(const Input &input, const VideoFormat &format) const
{
    const QRectF band = SlideLayouts::LowerThirdBand;
    const QRectF inner = band.adjusted(LowerThirdPaddingX, LowerThirdPaddingY, -LowerThirdPaddingX, -LowerThirdPaddingY);
    const auto size = [&format](double fraction) { return qRound(format.height * fraction); };

    std::vector<ObsLayer> layers;
    layers.push_back({solidColor(input.name + QStringLiteral(" · faixa"), LowerThirdBackground, format),
                      LayerFit::AreaFill, FrameFit::Fit, band});
    if (input.slide.body.isEmpty()) {
        layers.push_back(areaText(input.name, input.slide.title, size(LowerThirdTitleSize), inner));
        return layers;
    }
    const QRectF top(inner.x(), inner.y(), inner.width(), inner.height() / 2);
    layers.push_back(areaText(input.name, input.slide.title, size(LowerThirdTitleSize), top));
    layers.push_back(areaText(input.name + QStringLiteral(" · linha 2"), input.slide.body, size(LowerThirdBodySize),
                              top.translated(0, top.height())));
    return layers;
}

ObsLayer ObsSourceFactory::areaText(const QString &name, const QString &content, int size, QRectF area) const
{
    return {text(name, content, size, Qt::white), LayerFit::AreaText, FrameFit::Fit, area};
}

std::vector<ObsLayer> ObsSourceFactory::placeholderLayers(const Input &input, const QString &note,
                                                          const VideoFormat &format) const
{
    const QString content = input.name + QStringLiteral("\n") + note;
    std::vector<ObsLayer> layers;
    layers.push_back(
        {solidColor(input.name + QStringLiteral(" · fundo"), PlaceholderBackground, format), LayerFit::Fill});
    layers.push_back({text(input.name, content, PlaceholderTextSize, PlaceholderText), LayerFit::Contain});
    return layers;
}

std::vector<ObsLayer> ObsSourceFactory::transparentPlaceholderLayers(const Input &input) const
{
    // Imagens costumam ir para overlays (logos): sem fundo, para não cobrir o program.
    const QString content = input.name + QStringLiteral(" · ")
        + QCoreApplication::translate("ObsSourceFactory", "sem arquivo");
    std::vector<ObsLayer> layers;
    layers.push_back({text(input.name, content, CornerLabelSize, PlaceholderText), LayerFit::TopRight});
    return layers;
}

std::vector<ObsLayer> ObsSourceFactory::backgroundLayers(const Input &input, const VideoFormat &format) const
{
    const bool empty = input.kind == InputKind::List
        ? input.settings.value(QStringLiteral("items")).toList().isEmpty()
        : input.settings.value(QStringLiteral("file")).toString().isEmpty();
    if (empty)
        return placeholderLayers(input, QCoreApplication::translate("ObsSourceFactory", "nenhum arquivo ainda"), format);

    std::vector<ObsLayer> layers;
    layers.push_back({solidColor(input.name + QStringLiteral(" · fundo"), Qt::black, format), LayerFit::Fill});
    return layers;
}

std::vector<ObsLayer> ObsSourceFactory::screenLayers(const Input &input, const VideoFormat &format) const
{
    const QString display = input.settings.value(QStringLiteral("display")).toString();
    if (display.isEmpty())
        return placeholderLayers(input, QCoreApplication::translate("ObsSourceFactory", "sem tela escolhida"), format);

    OBSDataAutoRelease settings = obs_data_create();
    ObsPlatform::setScreenCapture(settings, display, input.settings.value(QStringLiteral("showCursor"), true).toBool());

    std::vector<ObsLayer> layers;
    layers.push_back({solidColor(input.name + QStringLiteral(" · fundo"), Qt::black, format), LayerFit::Fill});
    layers.push_back(framed(create(ObsPlatformNames::ScreenCapture, input.name, settings), input));
    return layers;
}

std::vector<ObsLayer> ObsSourceFactory::imageLayers(const Input &input) const
{
    const QString file = input.settings.value(QStringLiteral("file")).toString();
    if (file.isEmpty())
        return transparentPlaceholderLayers(input);

    // Sem fundo: PNG com transparência (logos) funciona como overlay por cima do program.
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_string(settings, "file", utf8(file).constData());
    std::vector<ObsLayer> layers;
    layers.push_back({create("image_source", input.name, settings), imageFit(input)});
    return layers;
}

// Input de plugin: uma imagem do tamanho do quadro, trocada pelo plugin (ObsInputScenes::setFrame).
// Começa sem arquivo (transparente).
std::vector<ObsLayer> ObsSourceFactory::pluginLayers(const Input &input) const
{
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_string(settings, "file", "");
    std::vector<ObsLayer> layers;
    layers.push_back({create("image_source", input.name, settings), LayerFit::Fill});
    return layers;
}

std::vector<ObsLayer> ObsSourceFactory::videoLayers(const Input &input, const VideoFormat &format) const
{
    const QString file = input.settings.value(QStringLiteral("file")).toString();
    if (file.isEmpty())
        return placeholderLayers(input, QCoreApplication::translate("ObsSourceFactory", "sem arquivo"), format);

    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_bool(settings, "is_local_file", true);
    obs_data_set_string(settings, "local_file", utf8(file).constData());
    obs_data_set_bool(settings, "looping", input.settings.value(QStringLiteral("loop"), false).toBool());
    // Nasce com o recomeço para não tocar sozinho ao ser criado; o ObsMediaResume o desliga em
    // seguida e o vídeo passa a guardar o ponto onde parou ao sair do ar.
    obs_data_set_bool(settings, "restart_on_activate", true);
    obs_data_set_bool(settings, "close_when_inactive", false);
    obs_data_set_bool(settings, "hw_decode", m_hardwareDecoding);

    std::vector<ObsLayer> layers;
    layers.push_back({solidColor(input.name + QStringLiteral(" · fundo"), Qt::black, format), LayerFit::Fill});
    layers.push_back(framed(create("ffmpeg_source", input.name, settings), input));
    return layers;
}

// Fundo preto atrás do stream: sem sinal (ou antes do primeiro quadro), o input fica preto.
// Endereço que não abre (preset editado à mão ou de outra versão): placeholder, como os outros
// tipos sem configuração, em vez de uma fonte tentando para sempre.
std::vector<ObsLayer> ObsSourceFactory::streamLayers(const Input &input, const VideoFormat &format) const
{
    if (const QString problem = StreamUrl::problem(StreamSource::fromSettings(input.settings), input.secret);
        !problem.isEmpty()) {
        qCWarning(lcEngine).noquote() << "Stream" << input.name << "não abre:" << problem;
        return placeholderLayers(input, QCoreApplication::translate("ObsSourceFactory", "endereço inválido"), format);
    }
    std::vector<ObsLayer> layers;
    layers.push_back({solidColor(input.name + QStringLiteral(" · fundo"), Qt::black, format), LayerFit::Fill});
    layers.push_back(framed(ObsStreamSource::create(input, m_hardwareDecoding), input));
    return layers;
}

// Como o Stream: fundo preto atrás da fonte (sem sinal, o input fica preto). Sem fonte escolhida
// (preset editado à mão) ou sem o runtime do NDI neste computador (preset de outro computador),
// placeholder com o motivo.
std::vector<ObsLayer> ObsSourceFactory::networkLayers(const Input &input, const VideoFormat &format) const
{
    if (const QString problem = NdiSource::fromSettings(input.settings).problem(); !problem.isEmpty()) {
        qCWarning(lcEngine).noquote() << "NDI" << input.name << "não abre:" << problem;
        return placeholderLayers(input, QCoreApplication::translate("ObsSourceFactory", "sem fonte NDI escolhida"),
                                 format);
    }
    if (!m_inputTypes.contains(QString::fromLatin1(ObsNdiSource::Id)))
        return placeholderLayers(
            input, QCoreApplication::translate("ObsSourceFactory", "NDI não instalado neste computador"), format);
    std::vector<ObsLayer> layers;
    layers.push_back({solidColor(input.name + QStringLiteral(" · fundo"), Qt::black, format), LayerFit::Fill});
    layers.push_back(framed(ObsNdiSource::create(input), input));
    return layers;
}

// Página transparente (overlay) sem fundo, para entrar por cima do program; com fundo, preto em
// volta de uma página de outra proporção (vertical). Sem o obs-browser no pacote ou com endereço
// que não abre (preset editado à mão), placeholder.
std::vector<ObsLayer> ObsSourceFactory::browserLayers(const Input &input, const VideoFormat &format) const
{
    const BrowserSource page = BrowserSource::fromSettings(input.settings);
    if (const QString problem = BrowserUrl::problem(page.url); !problem.isEmpty()) {
        qCWarning(lcEngine).noquote() << "Navegador" << input.name << "não abre:" << problem;
        return placeholderLayers(input, QCoreApplication::translate("ObsSourceFactory", "endereço inválido"), format);
    }
    if (!ObsBrowserSource::available())
        return placeholderLayers(
            input, QCoreApplication::translate("ObsSourceFactory", "navegador não incluído neste pacote"), format);
    std::vector<ObsLayer> layers;
    if (!page.transparent)
        layers.push_back({solidColor(input.name + QStringLiteral(" · fundo"), Qt::black, format), LayerFit::Fill});
    layers.push_back({ObsBrowserSource::create(page, input.name), LayerFit::Whole});
    return layers;
}

LayerFit ObsSourceFactory::imageFit(const Input &input)
{
    const QString fit = input.settings.value(QStringLiteral("fit"), QStringLiteral("contain")).toString();
    if (fit == QLatin1String("fill"))
        return LayerFit::Fill;
    if (fit == QLatin1String("corner"))
        return LayerFit::TopRight;
    return LayerFit::Contain;
}

ObsLayer ObsSourceFactory::framed(OBSSourceAutoRelease source, const Input &input)
{
    return {std::move(source), LayerFit::Frame, FrameFits::of(input)};
}

OBSSourceAutoRelease ObsSourceFactory::create(const char *type, const QString &name, obs_data_t *settings) const
{
    OBSSourceAutoRelease source = obs_source_create_private(type, utf8(name).constData(), settings);
    if (!source)
        qCWarning(lcEngine) << "Fonte não criada:" << type << name;
    return source;
}

OBSSourceAutoRelease ObsSourceFactory::camera(const Input &input, const QString &device) const
{
    const QString type = firstAvailable(ObsCameraTypes::Preferred);
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_string(settings, ObsPlatformNames::CameraDeviceSetting, utf8(device).constData());
    // Sem buffer: cada quadro da câmera vai para a tela assim que chega (obs_source_set_async_unbuffered
    // no plugin). Já é o padrão das três versões do plugin; fica escrito para nunca virar buffer.
    obs_data_set_bool(settings, "buffering", false);
    applyResolution(settings, input, device);
    return obs_source_create_private(utf8(type).constData(), utf8(input.name).constData(), settings);
}

// Pedida e não aceita por esta câmera (preset de outro computador): fica na automática e avisa.
void ObsSourceFactory::applyResolution(obs_data_t *settings, const Input &input, const QString &device) const
{
    const QString wanted = CameraResolution::of(input);
    const QStringList supported =
        m_cameraResolutions ? m_cameraResolutions(device) : PlatformDevices::cameraResolutions(device);
    if (!ObsCameraTypes::applyResolution(settings, wanted, supported))
        qCWarning(lcEngine) << "Resolução" << wanted << "não suportada pela câmera" << input.name << "; usando a automática";
}

OBSSourceAutoRelease ObsSourceFactory::text(const QString &name, const QString &content, int size,
                                            QColor color) const
{
    const QString type = firstAvailable({"text_ft2_source_v2", "text_ft2_source"});

    OBSDataAutoRelease font = obs_data_create();
    obs_data_set_string(font, "face", ObsPlatformNames::TextFont);
    obs_data_set_string(font, "style", "Bold");
    obs_data_set_int(font, "size", size);
    obs_data_set_int(font, "flags", 0);

    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_obj(settings, "font", font);
    obs_data_set_string(settings, "text", utf8(content).constData());
    obs_data_set_int(settings, "color1", obsColor(color));
    obs_data_set_int(settings, "color2", obsColor(color));
    return obs_source_create_private(utf8(type).constData(), utf8(name + QStringLiteral(" · texto")).constData(),
                                     settings);
}

} // namespace fourclip
