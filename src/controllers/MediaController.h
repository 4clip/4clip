#pragma once

#include "Engine.h"

#include <QObject>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class InputModel;
class PluginActions;
struct Input;

// Controles de mídia sob os monitores: tocar/pausar, recomeçar, avançar, voltar e ir para um
// ponto (Vídeo e Lista), página anterior/próxima (Slides) e anterior/próxima de um input de plugin
// que informa a posição (PluginHost::setInputPosition; Hinário: as telas do hino). Valida os ids
// vindos do QML.
//
// Avançar e voltar:
//   Lista/Slides  próximo/anterior item da sequência (Engine::stepSequence). Na Lista, "voltar"
//                 depois dos primeiros segundos recomeça o item atual, como num player de música.
//   Plugin        as ações próxima/anterior do tipo do input (PluginActions::step).
//   Vídeo único   "avançar" vai para o fim (a mídia termina, ou volta ao início se repete);
//                 "voltar" recomeça.
//
// Reiniciar (first): Lista/Slides voltam ao primeiro item da ordem de reprodução (na Lista, já no
// primeiro, recomeça o item); plugin roda a ação "primeira" do tipo (PluginActions::first).
//
// Repetir (só Vídeo): troca o "loop" do input e manda ao motor na mesma fonte (no ar, o vídeo
// segue de onde está). Na Lista a repetição é da sequência e só muda pelas propriedades.
//
// O estado vem dos papéis de mídia/sequência do InputModel; `changed(id)` avisa o QML para reler
// `status(id)`.
class MediaController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

public:
    // "Voltar" na Lista recomeça o item se ele já tocou mais que isto.
    static constexpr int RestartThresholdMs = 3000;

    MediaController(Engine *engine, InputModel *inputs, QObject *parent = nullptr);
    // Os plugins nascem depois (AppController::createPlugins); sem eles, input de plugin não anda.
    void setPluginActions(PluginActions *plugins) { m_plugins = plugins; }

    Q_INVOKABLE void playPause(int inputId);
    Q_INVOKABLE void restart(int inputId);
    Q_INVOKABLE void seek(int inputId, int positionMs);
    Q_INVOKABLE void next(int inputId);
    Q_INVOKABLE void previous(int inputId);
    Q_INVOKABLE void first(int inputId);
    Q_INVOKABLE void toggleLoop(int inputId);

    // Para a barra sob o monitor. Vazio se o input não tem mídia. Chaves:
    //   timeline (bool), stepping (bool, tem itens), slides (bool), pluginSteps (bool, input de
    //   plugin com posição), playing (bool), looping (bool),
    //   loopable (bool, a repetição muda por toggleLoop), seekable (bool), durationMs,
    //   progress (0..1), elapsedText ("0:12"), remainingText ("-0:28"),
    //   itemNumber (1 = primeiro), itemCount.
    Q_INVOKABLE QVariantMap status(int inputId) const;

signals:
    void changed(int inputId);

private:
    struct Media
    {
        const Input *input = nullptr;
        int positionMs = 0;
        int durationMs = 0;
        MediaState state = MediaState::None;
        int itemIndex = -1; // posição na Lista/Slides (0 = primeiro)
        int itemCount = 0;
    };

    Media media(InputId id) const; // input == nullptr se não existe ou não tem mídia
    void stepPlugin(InputId inputId, int delta);
    void onDataChanged(int firstRow, int lastRow, const QList<int> &roles);
    void announceAll();

    Engine *m_engine = nullptr;
    InputModel *m_inputs = nullptr;
    PluginActions *m_plugins = nullptr;
};

} // namespace fourclip
