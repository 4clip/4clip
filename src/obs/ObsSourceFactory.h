#pragma once

#include "FrameFit.h"
#include "Input.h"
#include "Project.h"

#include <QColor>
#include <QRectF>
#include <QStringList>

#include <obs.hpp>

#include <functional>
#include <initializer_list>
#include <span>
#include <utility>
#include <vector>

namespace fourclip {

// Como uma camada ocupa o quadro do input.
enum class LayerFit {
    Fill,     // estica até o quadro todo (fundos)
    Contain,  // cabe inteira numa área com margem, centralizada (texto, imagens)
    TopRight, // tamanho natural, no canto superior direito da área segura (selos, logos)
    Whole,    // cabe inteira no quadro todo, sem margem (páginas do navegador)
    Frame,    // segue o enquadramento do input (`ObsLayer::frame`, ObsFrameFit): câmera, tela, vídeo, stream
    AreaFill, // estica até a área `ObsLayer::area` (a faixa do lower third)
    AreaText, // tamanho natural dentro de `ObsLayer::area`, à esquerda; só encolhe se não couber
};

struct ObsLayer
{
    OBSSourceAutoRelease source;
    LayerFit fit = LayerFit::Fill;
    FrameFit frame = FrameFit::Fit; // só LayerFit::Frame
    QRectF area = {};               // só AreaFill e AreaText: frações do quadro (x, y, largura, altura)
};

// Traduz um Input do domínio nas fontes da libobs que o desenham.
// Os ids de fonte mudam entre versões do OBS (color_source, color_source_v3...),
// então cada tipo é escolhido numa lista de preferência entre os que os plugins registraram.
class ObsSourceFactory
{
public:
    ObsSourceFactory();

    std::vector<ObsLayer> layersFor(const Input &input, const VideoFormat &format) const;
    OBSSourceAutoRelease solidColor(const QString &name, QColor color, const VideoFormat &format) const;
    // Troca a cor (inclusive o alfa) de uma fonte criada por solidColor.
    static void recolor(obs_source_t *source, QColor color);

    // Vídeos, itens de lista e streams criados daqui em diante abrem pela GPU ("hw_decode" da
    // ffmpeg_source). Os já criados só mudam quando o input é refeito.
    void setHardwareDecoding(bool on) { m_hardwareDecoding = on; }
    bool hardwareDecoding() const { return m_hardwareDecoding; }

    // As resoluções que uma câmera aceita (ids de CameraResolution::known).
    using CameraResolutions = std::function<QStringList(const QString &device)>;
    // De onde elas vêm: no motor, as guardadas da última leitura (ObsCameraScan). Sem isto,
    // pergunta ao sistema a cada câmera criada (PlatformDevices), o que no Windows enumera o
    // DirectShow inteiro na thread da interface.
    void setCameraResolutions(CameraResolutions lookup) { m_cameraResolutions = std::move(lookup); }

private:
    QString firstAvailable(std::initializer_list<const char *> candidates) const;
    QString firstAvailable(std::span<const char *const> candidates) const;

    std::vector<ObsLayer> cameraLayers(const Input &input, const VideoFormat &format) const;
    std::vector<ObsLayer> slideLayers(const Input &input, const VideoFormat &format) const;
    std::vector<ObsLayer> lowerThirdLayers(const Input &input, const VideoFormat &format) const;
    ObsLayer areaText(const QString &name, const QString &content, int size, QRectF area) const;
    std::vector<ObsLayer> placeholderLayers(const Input &input, const QString &note, const VideoFormat &format) const;
    std::vector<ObsLayer> transparentPlaceholderLayers(const Input &input) const;
    std::vector<ObsLayer> backgroundLayers(const Input &input, const VideoFormat &format) const;
    std::vector<ObsLayer> screenLayers(const Input &input, const VideoFormat &format) const;
    std::vector<ObsLayer> imageLayers(const Input &input) const;
    std::vector<ObsLayer> pluginLayers(const Input &input) const;
    std::vector<ObsLayer> videoLayers(const Input &input, const VideoFormat &format) const;
    std::vector<ObsLayer> streamLayers(const Input &input, const VideoFormat &format) const;
    std::vector<ObsLayer> networkLayers(const Input &input, const VideoFormat &format) const;
    std::vector<ObsLayer> browserLayers(const Input &input, const VideoFormat &format) const;
    static LayerFit imageFit(const Input &input);
    // A fonte de vídeo do input, no enquadramento dele (FrameFits).
    static ObsLayer framed(OBSSourceAutoRelease source, const Input &input);
    OBSSourceAutoRelease create(const char *type, const QString &name, obs_data_t *settings) const;

    OBSSourceAutoRelease camera(const Input &input, const QString &device) const;
    void applyResolution(obs_data_t *settings, const Input &input, const QString &device) const;
    OBSSourceAutoRelease text(const QString &name, const QString &content, int size, QColor color) const;

    QStringList m_inputTypes;
    bool m_hardwareDecoding = true;
    CameraResolutions m_cameraResolutions;
};

} // namespace fourclip
