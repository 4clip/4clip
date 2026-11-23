#include "NdiLibrary.h"

#include <QFileInfo>

#include <functional>
#include <vector>

namespace take {

namespace {

enum class Requirement {
    Required, // sem ele o runtime não serve
    Optional, // resolvido se existir (log, ou recurso de um item seguinte do NDI)
};

struct Symbol
{
    const char *name;
    Requirement requirement;
    std::function<void(QFunctionPointer)> assign;
};

template<typename Fn>
Symbol symbol(const char *name, Fn &slot, Requirement requirement)
{
    return {name, requirement, [&slot](QFunctionPointer address) { slot = reinterpret_cast<Fn>(address); }};
}

// A tabela é dado, não regra: um símbolo por linha. As funções do input NDI (find/recv) ficam
// opcionais até o input existir; aí passam a obrigatórias.
std::vector<Symbol> symbols(ndi::NdiApi &api)
{
    using enum Requirement;
    return {
        symbol("NDIlib_initialize", api.initialize, Required),
        symbol("NDIlib_destroy", api.destroy, Required),
        symbol("NDIlib_version", api.version, Required),
        symbol("NDIlib_is_supported_CPU", api.supportedCpu, Required),
        symbol("NDIlib_send_create", api.sendCreate, Required),
        symbol("NDIlib_send_destroy", api.sendDestroy, Required),
        symbol("NDIlib_send_send_video_v2", api.sendVideo, Required),
        symbol("NDIlib_send_send_audio_v3", api.sendAudio, Required),
        symbol("NDIlib_send_get_no_connections", api.sendConnections, Required),
        symbol("NDIlib_send_get_source_name", api.sendSourceName, Optional),
        symbol("NDIlib_find_create_v2", api.findCreate, Optional),
        symbol("NDIlib_find_destroy", api.findDestroy, Optional),
        symbol("NDIlib_find_get_current_sources", api.findSources, Optional),
        symbol("NDIlib_recv_create_v3", api.recvCreate, Optional),
        symbol("NDIlib_recv_destroy", api.recvDestroy, Optional),
        symbol("NDIlib_recv_capture_v3", api.recvCapture, Optional),
        symbol("NDIlib_recv_free_video_v2", api.recvFreeVideo, Optional),
        symbol("NDIlib_recv_free_audio_v3", api.recvFreeAudio, Optional),
        symbol("NDIlib_recv_free_metadata", api.recvFreeMetadata, Optional),
        symbol("NDIlib_recv_set_tally", api.recvSetTally, Optional),
    };
}

} // namespace

NdiLibrary::NdiLibrary(const QString &path)
    : m_library(path)
{
}

RuntimeState NdiLibrary::load()
{
    if (!QFileInfo::exists(m_library.fileName()))
        return RuntimeState::Missing;
    if (!m_library.load())
        return RuntimeState::Incomplete;
    resolveAll();
    return m_missing.isEmpty() ? RuntimeState::Ready : RuntimeState::Incomplete;
}

void NdiLibrary::unloadRejected()
{
    m_api = {};
    if (m_library.isLoaded())
        static_cast<void>(m_library.unload()); // falhar aqui só deixa a imagem carregada
}

QString NdiLibrary::version() const
{
    const char *text = m_api.version ? m_api.version() : nullptr;
    return text ? QString::fromUtf8(text) : QString();
}

void NdiLibrary::resolveAll()
{
    m_missing.clear();
    for (const Symbol &entry : symbols(m_api)) {
        const QFunctionPointer address = m_library.resolve(entry.name);
        entry.assign(address);
        if (!address && entry.requirement == Requirement::Required)
            m_missing.append(QLatin1String(entry.name));
    }
}

} // namespace take
