#pragma once

#include "NdiAbi.h"
#include "NdiSourceInfo.h"

#include <QTimer>

#include <functional>
#include <memory>

namespace fourclip {

class NdiFinder;

// Procura fontes NDI enquanto ligada: cria o NdiFinder ao ligar, lê a lista a cada segundo e
// avisa quando ela muda, mais uma vez logo depois de ligar (na fila do Qt). Desligar destrói a
// busca. Tudo na thread do Qt: a leitura do NDI não bloqueia, não precisa de thread própria.
class NdiDiscovery
{
public:
    using Changed = std::function<void(const NdiSourceList &sources)>;

    static constexpr int PollMs = 1000;

    NdiDiscovery(const ndi::NdiApi &api, Changed changed);
    ~NdiDiscovery();

    NdiDiscovery(const NdiDiscovery &) = delete;
    NdiDiscovery &operator=(const NdiDiscovery &) = delete;

    void start();
    void stop();
    bool active() const { return m_finder != nullptr; }

private:
    void poll();

    const ndi::NdiApi &m_api;
    Changed m_changed;
    std::unique_ptr<NdiFinder> m_finder;
    NdiSourceList m_last;
    bool m_announced = false; // a primeira lista depois de ligar já foi avisada
    QTimer m_timer;
};

} // namespace fourclip
