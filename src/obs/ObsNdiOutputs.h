#pragma once

#include "Engine.h"
#include "NdiAbi.h"
#include "OutputSettings.h"

#include <QList>
#include <QString>

#include <array>
#include <functional>
#include <memory>

#include <obs.h>

namespace fourclip {

class ObsNdiOutput;

// As saídas NDI do ObsEngine, uma por saída externa (até ExternalOutputCount), cada uma com o
// seu sender ("4clip N"). Recebe os pedidos do motor (start/stop por slot) e mantém os views
// coerentes com o resto do motor: preview que mudou, input apagado, cenas refeitas e troca de
// formato do vídeo. Os avisos saem por `report` (o motor os põe na fila do Qt).
class ObsNdiOutputs
{
public:
    // Cena do preview ou de um input (sem posse); nullptr se não existe.
    using SceneLookup = std::function<obs_source_t *(const DisplayTarget &)>;
    // Estado confirmado de um slot; `error` (já traduzido) vazio quando não houve falha.
    using Report = std::function<void(int slot, bool active, const QString &error)>;

    struct Context
    {
        const ndi::NdiApi *api = nullptr; // nullptr: runtime do NDI não está pronto
        audio_t *master = nullptr;
        int sampleRate = 0;
        SceneLookup scenes;
        Report report;
    };

    explicit ObsNdiOutputs(Context context);
    ~ObsNdiOutputs();
    ObsNdiOutputs(const ObsNdiOutputs &) = delete;
    ObsNdiOutputs &operator=(const ObsNdiOutputs &) = delete;

    // Um novo start no slot ligado troca a fonte, mantendo o sender (mesmo nome na rede).
    void start(int slot, const EngineOutputRequest &request);
    void stop(int slot);
    // O preview mudou: as saídas com fonte Preview passam a mandar a cena nova.
    void retargetPreview();
    // O input vai ser apagado: as saídas que o mandam param (avisam false).
    void dropInput(InputId input);
    // Em volta de um rebuild (ObsSourcesRebuild): os views soltam a cena de `input` (NoInput:
    // todas) e depois voltam para as cenas atuais.
    void releaseScenes(InputId input);
    void restoreScenes();
    // Em volta do obs_reset_video: soltam o vídeo (callbacks e views), mantendo os senders.
    void suspend();
    void resume();
    // Inputs que alguma saída manda (contam como mostrados pelo 4clip).
    QList<InputId> inputTargets() const;

private:
    bool validSlot(int slot) const { return slot >= 0 && slot < ExternalOutputCount; }
    ObsNdiOutput *ensureOutput(int slot, const EngineOutputRequest &request, QString *error);
    void fail(int slot, const QString &reason);
    void stopSilently(int slot);

    Context m_context;
    std::array<std::unique_ptr<ObsNdiOutput>, ExternalOutputCount> m_outputs;
    bool m_suspended = false;
};

} // namespace fourclip
