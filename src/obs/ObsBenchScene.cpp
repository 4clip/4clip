#include "ObsBenchScene.h"

#include "ObsLayout.h"

#include <array>
#include <cmath>

namespace fourclip {

namespace {

constexpr int FadeMs = 700;        // a cada segundo, 0,7 s com as duas cenas na tela
constexpr float SmallRatio = 0.4f; // imagens menores: 40% do quadro
constexpr float BoxRatio = 0.33f;
constexpr float Travel = 0.3f;     // quanto do quadro as peças percorrem
constexpr float Spin = 40.0f;      // graus por segundo
constexpr uint32_t GpuStartChannel = 0; // o canvas desenha os canais em ordem
constexpr uint32_t SceneChannel = 1;
constexpr uint32_t GpuEndChannel = 2;
// Caixas semitransparentes (0xAABBGGRR): misturar cores pesa a GPU como títulos e tarjas.
constexpr std::array<long long, 3> BoxColors{0x80D08A2Bll, 0x8040C8F0ll, 0x80E04F8Bll};

} // namespace

ObsBenchScene::ObsBenchScene(const VideoFormat &format, const QString &image)
    : m_format(format)
{
    createCanvas();
    if (!m_canvas)
        return;
    createSources(image);
    m_scenes.emplace_back(buildScene("4clip · teste A", 0.0f));
    m_scenes.emplace_back(buildScene("4clip · teste B", 1.7f));
    m_transition = obs_source_create_private("fade_transition", "4clip · teste (transição)", nullptr);
    if (!m_transition)
        return;
    obs_transition_set_size(m_transition, uint32_t(format.width), uint32_t(format.height));
    obs_transition_set(m_transition, obs_scene_get_source(m_scenes.front()));
    m_gpu = std::make_unique<ObsGpuProfiler>();
    attachChannels();
}

// Ordem segura: o canvas para de desenhar a transição, as cenas saem dele e só então ele é
// removido (o mix dele sai do laço de render na hora, sob o mesmo mutex do render).
ObsBenchScene::~ObsBenchScene()
{
    if (!m_canvas)
        return;
    detachChannels();
    m_gpu.reset();
    m_transition = nullptr;
    m_moving.clear();
    for (OBSSceneAutoRelease &scene : m_scenes) {
        obs_canvas_scene_remove(scene);
        scene = nullptr;
    }
    m_boxes.clear();
    m_image = nullptr;
    obs_canvas_remove(m_canvas);
    obs_canvas_release(m_canvas);
}

video_t *ObsBenchScene::video() const
{
    return m_canvas ? obs_canvas_get_video(m_canvas) : nullptr;
}

void ObsBenchScene::attachChannels()
{
    obs_canvas_set_channel(m_canvas, GpuStartChannel, m_gpu->startMarker());
    obs_canvas_set_channel(m_canvas, SceneChannel, m_transition);
    obs_canvas_set_channel(m_canvas, GpuEndChannel, m_gpu->endMarker());
}

// Sob o mutex dos canais: quando volta, a thread de vídeo não está desenhando nenhum deles.
void ObsBenchScene::detachChannels()
{
    for (const uint32_t channel : {GpuStartChannel, SceneChannel, GpuEndChannel})
        obs_canvas_set_channel(m_canvas, channel, nullptr);
}

// Mesma configuração do program (cor, conversão, cadência), outro tamanho.
void ObsBenchScene::createCanvas()
{
    obs_video_info ovi{};
    if (!obs_get_video_info(&ovi))
        return;
    ovi.base_width = ovi.output_width = uint32_t(m_format.width);
    ovi.base_height = ovi.output_height = uint32_t(m_format.height);
    m_canvas = obs_canvas_create_private("4clip · teste de desempenho", &ovi, EPHEMERAL);
}

void ObsBenchScene::createSources(const QString &image)
{
    OBSDataAutoRelease imageSettings = obs_data_create();
    obs_data_set_string(imageSettings, "file", image.toUtf8().constData());
    m_image = obs_source_create_private("image_source", "4clip · teste (imagem)", imageSettings);
    for (long long color : BoxColors) {
        OBSDataAutoRelease settings = obs_data_create();
        obs_data_set_int(settings, "color", color);
        obs_data_set_int(settings, "width", int(float(m_format.width) * BoxRatio));
        obs_data_set_int(settings, "height", int(float(m_format.height) * BoxRatio));
        m_boxes.emplace_back(obs_source_create_private("color_source_v3", "4clip · teste (caixa)", settings));
    }
}

obs_scene_t *ObsBenchScene::buildScene(const char *name, float phase)
{
    obs_scene_t *scene = obs_canvas_scene_create(m_canvas, name);
    if (m_image)
        ObsLayout::fitInto(obs_scene_add(scene, m_image), m_format, 0.0f, OBS_BOUNDS_SCALE_OUTER);
    for (const OBSSourceAutoRelease &box : m_boxes)
        addMoving(scene, box, phase += 1.1f, 0.0f);
    addMoving(scene, m_image, phase + 0.5f, SmallRatio);
    addMoving(scene, m_image, phase + 2.3f, SmallRatio);
    return scene;
}

void ObsBenchScene::addMoving(obs_scene_t *scene, obs_source_t *source, float phase, float sizeRatio)
{
    if (!source)
        return;
    obs_sceneitem_t *item = obs_scene_add(scene, source);
    if (sizeRatio > 0.0f) {
        vec2 bounds;
        vec2_set(&bounds, float(m_format.width) * sizeRatio, float(m_format.height) * sizeRatio);
        obs_sceneitem_set_bounds_type(item, OBS_BOUNDS_SCALE_INNER);
        obs_sceneitem_set_bounds(item, &bounds);
    }
    m_moving.push_back({item, phase});
}

void ObsBenchScene::animate(double seconds)
{
    const auto t = float(seconds);
    const auto width = float(m_format.width);
    const auto height = float(m_format.height);
    for (const Moving &moving : m_moving) {
        vec2 position;
        vec2_set(&position, width * (0.35f + Travel * std::sin(t + moving.phase)),
                 height * (0.35f + Travel * std::cos(t * 0.8f + moving.phase)));
        obs_sceneitem_set_pos(moving.item, &position);
        obs_sceneitem_set_rot(moving.item, std::fmod(t * Spin + moving.phase * Spin, 360.0f));
    }
    const int second = int(seconds);
    if (second == m_lastSwitch || !m_transition || m_scenes.size() < 2)
        return;
    m_lastSwitch = second;
    obs_source_t *next = obs_scene_get_source(m_scenes.at(size_t(second) % m_scenes.size()));
    obs_transition_start(m_transition, OBS_TRANSITION_MODE_AUTO, FadeMs, next);
}

} // namespace fourclip
