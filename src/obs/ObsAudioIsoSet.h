#pragma once

#include "Engine.h"

#include <QObject>
#include <QTimer>

#include <obs.hpp>

#include <functional>
#include <memory>
#include <vector>

namespace fourclip {

class ObsAudioIsoFile;

// Os WAV do MultiCorder (inputs só de áudio), um ObsAudioIsoFile por input. Um QTimer na thread
// do Qt passa o som dos anéis para o disco a cada 100 ms (cerca de 29 kB por arquivo a 48 kHz):
// a thread de áudio da libobs nunca escreve em disco.
class ObsAudioIsoSet : public QObject
{
    Q_OBJECT

public:
    // Fonte de mídia de um input (sem transferir posse); nullptr se não tem.
    using MediaLookup = std::function<obs_source_t *(InputId)>;
    struct Failure
    {
        InputId input = NoInput;
        QString reason;
    };
    // Arquivos que pararam sozinhos no meio (disco cheio, limite do WAV), já fechados.
    using FailureReport = std::function<void(const std::vector<Failure> &)>;

    explicit ObsAudioIsoSet(FailureReport failed, QObject *parent = nullptr);
    ~ObsAudioIsoSet() override;
    ObsAudioIsoSet(const ObsAudioIsoSet &) = delete;
    ObsAudioIsoSet &operator=(const ObsAudioIsoSet &) = delete;

    // Abre um WAV por alvo, todos no mesmo começo. Devolve os que não abriram (sem fonte de
    // mídia, áudio da libobs sem formato, arquivo que não pôde ser criado).
    std::vector<Failure> start(const QList<IsoTarget> &targets, const MediaLookup &media);
    // Fecha todos, completando o silêncio até agora.
    void stop();
    // Fecha o arquivo de `input`. true se havia um.
    bool dropInput(InputId input);
    // A fonte de `input` foi (ou vai ser) refeita: escuta `source` (nullptr só solta).
    void retarget(InputId input, obs_source_t *source);
    bool active() const { return !m_files.empty(); }

private:
    std::unique_ptr<ObsAudioIsoFile> openFile(const IsoTarget &target, obs_source_t *source, int sampleRate,
                                              quint64 startNs, QString *error);
    void drainAll();

    FailureReport m_failed;
    QTimer m_timer;
    std::vector<std::unique_ptr<ObsAudioIsoFile>> m_files;
};

} // namespace fourclip
