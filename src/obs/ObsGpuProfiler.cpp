#include "ObsGpuProfiler.h"

#include <QtGlobal>

// As consultas de tempo do OpenGL no contexto da libobs (libobs-opengl nos dois sistemas).
#if defined(__APPLE__)
#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl3.h>
#else
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#endif

namespace take {

namespace {

constexpr double NsPerMs = 1'000'000.0;
const char *const MarkerId = "take_gpu_marker";
const char *const OwnerKey = "owner";
const char *const EdgeKey = "start";

// O que cada marcador guarda: de quem é e se abre ou fecha a medida.
struct Marker
{
    ObsGpuProfiler *owner = nullptr;
    bool opens = false;
};

} // namespace

ObsGpuProfiler::ObsGpuProfiler()
{
    registerMarker();
    for (const bool opens : {true, false}) {
        OBSDataAutoRelease settings = obs_data_create();
        obs_data_set_int(settings, OwnerKey, static_cast<long long>(reinterpret_cast<intptr_t>(this)));
        obs_data_set_bool(settings, EdgeKey, opens);
        (opens ? m_start : m_end) = obs_source_create_private(MarkerId, "Take · medidor de GPU", settings);
    }
}

// Quem usa tira os marcadores do canvas antes (sob o mutex dos canais): nenhum render em curso.
ObsGpuProfiler::~ObsGpuProfiler()
{
    m_start = nullptr;
    m_end = nullptr;
    obs_enter_graphics();
    for (GLuint &query : m_queries) {
        if (query != 0)
            glDeleteQueries(1, &query);
    }
    obs_leave_graphics();
}

void ObsGpuProfiler::restart()
{
    const std::lock_guard lock(m_mutex);
    m_sumMs = 0.0;
    m_count = 0;
}

double ObsGpuProfiler::averageMs() const
{
    const std::lock_guard lock(m_mutex);
    return m_count > 0 ? m_sumMs / m_count : -1.0;
}

// Um tipo de fonte só para os marcadores, registrado uma vez: desenha nada, só marca o tempo.
void ObsGpuProfiler::registerMarker()
{
    static const bool registered = [] {
        obs_source_info info{};
        info.id = MarkerId;
        info.type = OBS_SOURCE_TYPE_INPUT;
        info.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CUSTOM_DRAW;
        info.get_name = [](void *) { return "Take · medidor de GPU"; };
        info.create = &ObsGpuProfiler::createMarker;
        info.destroy = [](void *data) { delete static_cast<Marker *>(data); };
        info.video_render = &ObsGpuProfiler::renderMarker;
        info.get_width = [](void *) { return uint32_t(0); }; // obrigatórias para fonte de vídeo
        info.get_height = [](void *) { return uint32_t(0); };
        obs_register_source(&info);
        return true;
    }();
    Q_UNUSED(registered)
}

void *ObsGpuProfiler::createMarker(obs_data_t *settings, obs_source_t *source)
{
    Q_UNUSED(source)
    auto *marker = new Marker;
    marker->owner = reinterpret_cast<ObsGpuProfiler *>(static_cast<intptr_t>(obs_data_get_int(settings, OwnerKey)));
    marker->opens = obs_data_get_bool(settings, EdgeKey);
    return marker;
}

void ObsGpuProfiler::renderMarker(void *data, gs_effect_t *effect)
{
    Q_UNUSED(effect)
    const auto *marker = static_cast<const Marker *>(data);
    if (!marker->owner)
        return;
    if (marker->opens)
        marker->owner->beginFrame();
    else
        marker->owner->endFrame();
}

// Na thread de vídeo, com o contexto OpenGL da libobs. A consulta deste espaço foi posta
// Pending quadros atrás; se ainda não terminou, é descartada em vez de esperar.
void ObsGpuProfiler::beginFrame()
{
    m_slot = (m_slot + 1) % Pending;
    const auto slot = size_t(m_slot);
    if (m_queries.at(slot) == 0)
        glGenQueries(1, &m_queries.at(slot));
    else if (m_used.at(slot))
        collect(m_queries.at(slot));
    m_used.at(slot) = false;
    glBeginQuery(GL_TIME_ELAPSED, m_queries.at(slot));
    m_open = true;
}

void ObsGpuProfiler::endFrame()
{
    if (!m_open)
        return;
    glEndQuery(GL_TIME_ELAPSED);
    m_open = false;
    m_used.at(size_t(m_slot)) = true;
}

void ObsGpuProfiler::collect(unsigned query)
{
    GLint available = 0;
    glGetQueryObjectiv(query, GL_QUERY_RESULT_AVAILABLE, &available);
    if (!available)
        return;
    GLuint64 ns = 0;
    glGetQueryObjectui64v(query, GL_QUERY_RESULT, &ns);
    if (ns == 0)
        return;
    const std::lock_guard lock(m_mutex);
    m_sumMs += double(ns) / NsPerMs;
    ++m_count;
}

} // namespace take
