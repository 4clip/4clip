#include "ObsSourceFactory.h"

#include "CameraDevices.h"

#include "Logging.h"

#include <QCoreApplication>

namespace take {

namespace {

const QColor SlideBackground(0x0F, 0x1A, 0x2E);
const QColor PlaceholderBackground(0x15, 0x17, 0x1C);
const QColor PlaceholderText(0x9B, 0xA1, 0xAC);
constexpr int SlideTextSize = 72;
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
    if (input.kind == InputKind::Image)
        return transparentPlaceholderLayers(input);
    return placeholderLayers(input, QCoreApplication::translate("ObsSourceFactory", "arquivo ainda não escolhido"),
                             format);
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
    for (const char *candidate : candidates) {
        const QString type = QString::fromLatin1(candidate);
        if (m_inputTypes.contains(type))
            return type;
    }
    qCWarning(lcEngine) << "Nenhum tipo de fonte disponível entre" << QList<const char *>(candidates);
    return {};
}

std::vector<ObsLayer> ObsSourceFactory::cameraLayers(const Input &input, const VideoFormat &format) const
{
    QString device = input.settings.value(QStringLiteral("device")).toString();
    const QString type = firstAvailable({"macos-avcapture", "av_capture_input_v2", "av_capture_input"});
    if (device == QLatin1String("default"))
        device = defaultCameraDeviceId();

    qCInfo(lcEngine) << "Câmera" << input.name << "tipo" << type << "dispositivo" << (device.isEmpty() ? QStringLiteral("(nenhum)") : device);
    if (device.isEmpty() || type.isEmpty())
        return placeholderLayers(input, QCoreApplication::translate("ObsSourceFactory", "sem câmera configurada"),
                                 format);

    std::vector<ObsLayer> layers;
    layers.push_back({solidColor(input.name + QStringLiteral(" · fundo"), Qt::black, format), LayerFit::Fill});
    layers.push_back({camera(input, device), LayerFit::Contain});
    return layers;
}

std::vector<ObsLayer> ObsSourceFactory::slideLayers(const Input &input, const VideoFormat &format) const
{
    const QString content = input.slide.title + QStringLiteral("\n\n") + input.slide.body;
    std::vector<ObsLayer> layers;
    layers.push_back({solidColor(input.name + QStringLiteral(" · fundo"), SlideBackground, format), LayerFit::Fill});
    layers.push_back({text(input.name, content, SlideTextSize, Qt::white), LayerFit::Contain});
    return layers;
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

OBSSourceAutoRelease ObsSourceFactory::camera(const Input &input, const QString &device) const
{
    const QString type = firstAvailable({"macos-avcapture", "av_capture_input_v2", "av_capture_input"});
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_string(settings, "device", utf8(device).constData());
    return obs_source_create_private(utf8(type).constData(), utf8(input.name).constData(), settings);
}

OBSSourceAutoRelease ObsSourceFactory::text(const QString &name, const QString &content, int size,
                                            QColor color) const
{
    const QString type = firstAvailable({"text_ft2_source_v2", "text_ft2_source"});

    OBSDataAutoRelease font = obs_data_create();
    obs_data_set_string(font, "face", "Helvetica Neue");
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

} // namespace take
