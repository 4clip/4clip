#pragma once

#include "Project.h"

#include <QString>

namespace fourclip {

// Ciclo de vida do contexto da libobs: inicia, configura vídeo/áudio, carrega a
// lista permitida de plugins e encerra. Só pode existir um por processo.
class ObsRuntime
{
public:
    struct Paths
    {
        QString libraries;    // a libobs e o módulo gráfico (Contents/Frameworks; a pasta do 4clip.exe)
        QString plugins;      // os plugins da libobs (Contents/PlugIns; core/)
        QString data;         // dados da libobs fora dela (vazio no macOS; data/ no Windows)
        QString moduleConfig; // configurações gravadas pelos plugins
        // O layout de cada sistema: ObsPlatform::installedPaths().
    };

    ObsRuntime() = default;
    ~ObsRuntime();
    ObsRuntime(const ObsRuntime &) = delete;
    ObsRuntime &operator=(const ObsRuntime &) = delete;

    // Taxa de amostragem do áudio (44,1 ou 48 kHz). Vale só antes de start: obs_reset_audio
    // não pode rodar com fontes de áudio vivas.
    void setAudioSampleRate(int hz) { m_sampleRate = hz; }
    int audioSampleRate() const { return m_sampleRate; }

    // Em caso de falha devolve false e explica em `error`, em português, para o operador.
    bool start(const Paths &paths, const VideoFormat &format, QString *error);
    bool resetVideo(const VideoFormat &format, QString *error);
    bool started() const { return m_started; }
    // Placa de vídeo do contexto gráfico (GL_RENDERER: "Apple M2 Pro"); vazio antes de iniciar.
    QString rendererName() const { return m_renderer; }

private:
    bool resetAudio(QString *error);
    void loadPlugins();
    void readRenderer();

    Paths m_paths;
    bool m_started = false;
    QString m_renderer;
    int m_sampleRate = DefaultAudioSampleRate;
};

} // namespace fourclip
