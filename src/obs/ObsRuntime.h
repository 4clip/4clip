#pragma once

#include "Project.h"

#include <QString>

namespace take {

// Ciclo de vida do contexto da libobs: inicia, configura vídeo/áudio, carrega a
// lista permitida de plugins e encerra. Só pode existir um por processo.
class ObsRuntime
{
public:
    struct Paths
    {
        QString frameworks;   // onde estão libobs.framework e libobs-opengl.dylib
        QString plugins;      // onde estão os .plugin
        QString moduleConfig; // configurações gravadas pelos plugins

        // Layout dentro do Take.app (Contents/Frameworks e Contents/PlugIns).
        static Paths fromBundle();
    };

    ObsRuntime() = default;
    ~ObsRuntime();
    ObsRuntime(const ObsRuntime &) = delete;
    ObsRuntime &operator=(const ObsRuntime &) = delete;

    // Em caso de falha devolve false e explica em `error`, em português, para o operador.
    bool start(const Paths &paths, const VideoFormat &format, QString *error);
    bool resetVideo(const VideoFormat &format, QString *error);
    bool started() const { return m_started; }

private:
    bool resetAudio(QString *error);
    void loadPlugins();

    Paths m_paths;
    bool m_started = false;
};

} // namespace take
