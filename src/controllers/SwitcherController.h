#pragma once

#include "Engine.h"
#include "TBar.h"
#include "Input.h"

#include <QList>
#include <QObject>
#include <QPointer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace take {

class InputModel;

// Preview, program e transições (Cut, Quick Play, Fade/Merge/Wipe/Stinger, T-bar e FTB).
// Regras como no vMix:
//  - ao fim de uma transição, o que estava no ar volta para o preview;
//  - "Cut" no cartão de um input manda direto para o program sem mexer no preview;
//  - durante uma transição, novos comandos de transição são ignorados.
class SwitcherController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    Q_PROPERTY(int previewId READ previewId NOTIFY previewIdChanged)
    Q_PROPERTY(int programId READ programId NOTIFY programIdChanged)
    Q_PROPERTY(int incomingId READ incomingId NOTIFY transitioningChanged)
    Q_PROPERTY(bool transitioning READ transitioning NOTIFY transitioningChanged)
    Q_PROPERTY(double transitionPosition READ transitionPosition NOTIFY transitionPositionChanged)
    Q_PROPERTY(QString lastTransition READ lastTransition NOTIFY lastTransitionChanged)
    Q_PROPERTY(QVariantList transitions READ transitionsForQml CONSTANT)
    Q_PROPERTY(bool fadeToBlack READ fadeToBlack NOTIFY fadeToBlackChanged)
    // Transição automática em andamento: os botões de transição esperam ela acabar. Uma
    // transição manual parada no meio não bloqueia: CUT, Quick Play ou outra completam.
    Q_PROPERTY(bool busy READ busy NOTIFY transitioningChanged)
    // Onde desenhar a alça da T-bar: 0 = topo, 1 = base (ver TBar).
    Q_PROPERTY(double tbarHandle READ tbarHandle NOTIFY tbarHandleChanged)

public:
    struct Transition
    {
        QString name;
        TransitionKind kind;
        int durationMs;
    };

    SwitcherController(Engine *engine, const InputModel *inputs, QObject *parent = nullptr);

    // Estado inicial ao abrir um projeto. Não anima nada.
    void reset(InputId program, InputId preview);
    // O input foi removido: sai do program e do preview, e uma transição para ele é cancelada.
    void forgetInput(InputId input);

    InputId previewId() const { return m_previewId; }
    InputId programId() const { return m_programId; }
    InputId incomingId() const { return m_transitioning ? m_incomingId : NoInput; }
    bool transitioning() const { return m_transitioning; }
    double transitionPosition() const { return m_transitionPosition; }
    QString lastTransition() const { return m_lastTransition; }
    const QList<Transition> &transitions() const { return m_transitions; }
    bool fadeToBlack() const { return m_fadeToBlack; }
    bool busy() const { return m_transitioning && m_drive == Drive::Automatic; }
    double tbarHandle() const;

    Q_INVOKABLE void selectPreview(int inputId);
    Q_INVOKABLE void cut();
    Q_INVOKABLE void quickPlay();
    Q_INVOKABLE void runTransition(const QString &name);
    Q_INVOKABLE void cutDirect(int inputId);
    // Duplo clique num input: preview + Quick Play. Ignorado durante uma transição.
    Q_INVOKABLE void take(int inputId);
    // Andamento da transição manual (0 a 1); chegar a 1 completa.
    Q_INVOKABLE void setTBar(double position);
    // A alça foi arrastada até `handle` (0 topo, 1 base) / foi solta (completa, cancela ou
    // segura, ver TBar::release).
    Q_INVOKABLE void moveTBar(double handle);
    Q_INVOKABLE void releaseTBar();
    Q_INVOKABLE void toggleFadeToBlack();

signals:
    void previewIdChanged();
    void programIdChanged();
    void transitioningChanged();
    void transitionPositionChanged();
    void lastTransitionChanged();
    void fadeToBlackChanged();
    void tbarHandleChanged();

private:
    // Automatic: o motor anima e avisa o fim. Manual: a T-bar dita a posição e o fim.
    enum class Drive { Automatic, Manual };

    QVariantList transitionsForQml() const;
    const Transition *transitionNamed(const QString &name) const;
    void begin(const Transition &transition, Drive drive);
    void finish();
    void completeManual();
    void cancelManual();
    void setPosition(double position);
    void setLastTransition(const QString &name);

    QPointer<Engine> m_engine;
    const InputModel *m_inputs = nullptr;
    QList<Transition> m_transitions;

    InputId m_previewId = NoInput;
    InputId m_programId = NoInput;
    InputId m_incomingId = NoInput;
    bool m_transitioning = false;
    Drive m_drive = Drive::Automatic;
    TransitionKind m_activeKind = TransitionKind::Fade;
    double m_transitionPosition = 0.0;
    QString m_lastTransition;
    bool m_fadeToBlack = false;
    TBar m_tbar;
    bool m_tbarLatched = false; // completou neste gesto; espera soltar a alça
};

} // namespace take
