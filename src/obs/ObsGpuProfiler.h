#pragma once

#include <obs.hpp>

#include <array>
#include <mutex>

namespace fourclip {

// Tempo de GPU por quadro do que um canvas desenha, medido sem parar nada. Duas fontes
// marcadoras (privadas, invisíveis) vão nos canais antes e depois da cena; a thread de vídeo
// da libobs desenha os canais em ordem e cada marcador põe uma consulta de tempo da GPU
// (gs_timer) na fila: o intervalo entre elas é o tempo de GPU da cena. O resultado é lido
// quadros depois, quando a GPU já terminou, também na thread de vídeo — nada segura o contexto
// gráfico nem espera a GPU, então a medida não atrasa o program (a sonda antiga esvaziava a
// fila da GPU e causava os próprios quadros atrasados).
//
// O perfilador de fontes da libobs faria o mesmo, mas no OpenGL ele nunca entrega o tempo de
// GPU (gs_timer_range_create devolve nulo), por isso os marcadores.
class ObsGpuProfiler
{
public:
    ObsGpuProfiler();
    ~ObsGpuProfiler();
    ObsGpuProfiler(const ObsGpuProfiler &) = delete;
    ObsGpuProfiler &operator=(const ObsGpuProfiler &) = delete;

    // Vão nos canais antes e depois da cena; nulos se a libobs não criou.
    obs_source_t *startMarker() const { return m_start; }
    obs_source_t *endMarker() const { return m_end; }

    // Recomeça a média (início da janela de medida).
    void restart();
    // Milissegundos de GPU por quadro desde restart(); negativo sem nenhuma leitura (driver sem
    // consultas de tempo da GPU).
    double averageMs() const;

private:
    // Quadros entre pôr a consulta na fila e ler o resultado.
    static constexpr int Pending = 8;

    static void registerMarker();
    static void *createMarker(obs_data_t *settings, obs_source_t *source);
    static void renderMarker(void *data, gs_effect_t *effect);
    void beginFrame();
    void endFrame();
    void collect(unsigned query);

    OBSSourceAutoRelease m_start;
    OBSSourceAutoRelease m_end;
    // Consultas de tempo da GPU (ObsGpuQueries), só na thread de vídeo (e no destrutor).
    std::array<unsigned, Pending> m_queries{};
    std::array<bool, Pending> m_used{};
    int m_slot = -1;
    bool m_open = false;
    mutable std::mutex m_mutex; // protege a soma, lida na thread do Qt
    double m_sumMs = 0.0;
    int m_count = 0;
};

} // namespace fourclip
