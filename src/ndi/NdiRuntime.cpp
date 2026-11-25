#include "NdiRuntime.h"

#include "Logging.h"
#include "NdiLibrary.h"

namespace fourclip {

namespace {

QString whyRejected(const NdiLibrary &library)
{
    const QStringList missing = library.missingSymbols();
    return missing.isEmpty() ? library.errorString() : QStringLiteral("faltam %1").arg(missing.join(QStringLiteral(", ")));
}

} // namespace

NdiRuntime::NdiRuntime(const QStringList &candidates)
{
    for (const QString &path : candidates) {
        const RuntimeState result = tryCandidate(path);
        if (result == RuntimeState::Ready) {
            m_state = RuntimeState::Ready;
            return;
        }
        if (result == RuntimeState::Incomplete)
            m_state = RuntimeState::Incomplete;
    }
    if (m_state == RuntimeState::Missing)
        qCInfo(lcEngine) << "NDI: runtime não encontrado; a saída NDI fica indisponível";
    else
        qCInfo(lcEngine) << "NDI: runtime encontrado, mas nenhum serve; a saída NDI fica indisponível";
}

NdiRuntime::~NdiRuntime()
{
    if (m_state == RuntimeState::Ready && m_library)
        m_library->api().destroy();
}

const ndi::NdiApi *NdiRuntime::api() const
{
    return m_state == RuntimeState::Ready && m_library ? &m_library->api() : nullptr;
}

QString NdiRuntime::libraryPath() const
{
    return m_library ? m_library->path() : QString();
}

QString NdiRuntime::version() const
{
    return m_library ? m_library->version() : QString();
}

// Uma que não abre ou não tem os símbolos é descarregada; uma que abriu e não iniciou (CPU,
// initialize) fica carregada, sem uso: descarregar código que já rodou é o risco maior.
RuntimeState NdiRuntime::tryCandidate(const QString &path)
{
    auto library = std::make_unique<NdiLibrary>(path);
    const RuntimeState loaded = library->load();
    if (loaded == RuntimeState::Missing) {
        qCDebug(lcEngine) << "NDI: sem runtime em" << path;
        return loaded;
    }
    if (loaded != RuntimeState::Ready) {
        qCWarning(lcEngine) << "NDI: runtime em" << path << "não serve:" << whyRejected(*library);
        library->unloadRejected();
        return loaded;
    }
    const RuntimeState started = start(*library);
    if (started == RuntimeState::Ready) {
        m_library = std::move(library);
        qCInfo(lcEngine) << "NDI: runtime" << version() << "em" << path;
    }
    return started;
}

RuntimeState NdiRuntime::start(NdiLibrary &library)
{
    const ndi::NdiApi &api = library.api();
    if (!api.supportedCpu()) {
        qCWarning(lcEngine) << "NDI: o runtime em" << library.path() << "não aceita a CPU deste computador";
        return RuntimeState::Incomplete;
    }
    if (!api.initialize()) {
        qCWarning(lcEngine) << "NDI: o runtime em" << library.path() << "não iniciou";
        return RuntimeState::Incomplete;
    }
    return RuntimeState::Ready;
}

} // namespace fourclip
