#pragma once

#include "TransitionFallback.h"

#include <QList>
#include <QObject>
#include <QPointer>
#include <QTimer>

namespace fourclip {

class Engine;
class InputModel;
class TransitionsController;

// Decide quais stingers o motor pré-carrega (Engine::preloadStingers): os dos botões de
// transição e os das transições próprias dos inputs, nessa ordem, sem repetidos e só os que
// rodariam como Stinger (com vídeo, e o vídeo existindo: os outros já viram Fade). Assim o
// primeiro aperto de um stinger não espera o vídeo abrir.
//
// A lista é refeita quando o preset abre e quando um botão ou a transição de um input muda;
// vai ao motor só se mudou. As mudanças são juntadas por DebounceMs: digitar o ponto de corte
// não abre um vídeo a cada tecla.
class StingerPreload : public QObject
{
    Q_OBJECT

public:
    static constexpr int DebounceMs = 300;

    struct Parts
    {
        Engine *engine = nullptr;
        InputModel *inputs = nullptr;
        TransitionsController *transitions = nullptr;
        PlayableTransition::FileExists exists; // vazio: o disco de verdade
    };

    explicit StingerPreload(Parts parts, QObject *parent = nullptr);

    // A lista que vale agora (o que iria ao motor).
    QList<StingerSettings> wanted() const;

private:
    void watchInputs();
    void schedule() { m_debounce.start(); }
    void push();
    void collect(const TransitionSpec &spec, QList<StingerSettings> &into) const;

    QPointer<Engine> m_engine;
    QPointer<InputModel> m_inputs;
    QPointer<TransitionsController> m_transitions;
    PlayableTransition::FileExists m_exists;
    QTimer m_debounce;
    QList<StingerSettings> m_sent;
};

} // namespace fourclip
