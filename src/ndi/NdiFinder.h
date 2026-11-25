#pragma once

#include "NdiAbi.h"
#include "NdiSourceInfo.h"

#include <memory>

namespace fourclip {

// Procura fontes NDI na rede (RAII de NDIlib_find_create_v2 / NDIlib_find_destroy). Mostra também
// as fontes deste computador (as saídas NDI do próprio 4clip aparecem: quem decide o que fazer
// com elas é a interface). Sem grupos e sem IPs extras nesta etapa.
class NdiFinder
{
public:
    // nullptr se o NDI recusar criar a busca.
    static std::unique_ptr<NdiFinder> create(const ndi::NdiApi &api);
    ~NdiFinder();

    NdiFinder(const NdiFinder &) = delete;
    NdiFinder &operator=(const NdiFinder &) = delete;

    // As fontes achadas até agora, copiadas (NDIlib_find_get_current_sources não bloqueia).
    NdiSourceList sources() const;

private:
    explicit NdiFinder(const ndi::NdiApi &api);

    const ndi::NdiApi &m_api;
    ndi::FindInstance m_instance = nullptr;
};

} // namespace fourclip
