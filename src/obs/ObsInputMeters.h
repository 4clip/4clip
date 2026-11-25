#pragma once

#include "Engine.h"

#include <QList>

#include <obs.hpp>

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <unordered_map>
#include <vector>

namespace fourclip {

// Medidores por input: um obs_volmeter em cada fonte com som do input (nunca na cena, que não
// dispara os callbacks de áudio e levaria as camadas de outros inputs). O nível medido já vem
// depois dos filtros e do volume da aba Áudio; o mudo da libobs não zera a medida.
//
// Só a thread do Qt chama os métodos. O callback da libobs (thread de áudio) só grava atomics,
// sem ponteiro para o motor. O medidor não segura a fonte (o volmeter guarda o ponteiro sem
// referência e se solta no "destroy"); a identidade fica numa referência fraca, então refazer
// ou remover o input (e a porta do Stream esperando a fonte sair) continua funcionando.
class ObsInputMeters
{
public:
    // Fontes com som de um input agora (sem transferir posse); vazio se o input não existe.
    using SourcesOf = std::function<std::vector<obs_source_t *>(InputId)>;

    ObsInputMeters() = default;
    ObsInputMeters(const ObsInputMeters &) = delete;
    ObsInputMeters &operator=(const ObsInputMeters &) = delete;

    // Inputs a medir; solta os medidores de quem saiu.
    void setInputs(const QList<InputId> &inputs);
    bool isEmpty() const { return m_inputs.isEmpty(); }
    // Confere as fontes de cada input pedido (refeitas por update, troca de item da Lista,
    // página do plugin) e devolve um nível por input.
    QList<InputAudioLevel> poll(const SourcesOf &sourcesOf);
    void clear();

private:
    // Um por fonte com som.
    struct Tap
    {
        explicit Tap(obs_source_t *measured);
        ~Tap();
        Tap(const Tap &) = delete;
        Tap &operator=(const Tap &) = delete;

        bool isCurrent(const std::vector<obs_source_t *> &sources) const;

        OBSWeakSourceAutoRelease source; // identidade, sem segurar a fonte
        OBSVolMeter meter;
        std::atomic<float> leftDb;
        std::atomic<float> rightDb;
        std::atomic<uint64_t> lastNs{0}; // último callback (os_gettime_ns); 0 = nenhum ainda
    };
    using Taps = std::vector<std::unique_ptr<Tap>>;

    static void onLevels(void *data, const float magnitude[], const float peak[], const float inputPeak[]);
    static void refreshTaps(Taps &taps, const std::vector<obs_source_t *> &sources);
    static InputAudioLevel levelOf(InputId input, const Taps &taps);

    QList<InputId> m_inputs;
    std::unordered_map<InputId, Taps> m_taps;
};

} // namespace fourclip
