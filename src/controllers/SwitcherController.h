#pragma once

#include "Engine.h"
#include "Input.h"
#include "TBar.h"
#include "TransitionsController.h"

#include <QList>
#include <QObject>
#include <QPointer>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class InputModel;

// Preview, program e transições (Cut, Quick Play, os 4 botões, T-bar e FTB). O que cada botão
// roda vem do TransitionsController. Regras como no vMix:
//  - ao fim de uma transição, o que estava no ar volta para o preview;
//  - "Cut" no cartão de um input manda direto para o program sem mexer no preview;
//  - Quick Play (e o duplo clique) usa a transição própria do input que vai entrar, se ele
//    tiver uma; senão, o primeiro botão;
//  - a T-bar usa a última transição com duração (a configuração atual dela);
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
    // O que o motor está rodando: {kind, wipeDirection} ("Fade", "left"...). Um Stinger sem vídeo
    // ou que não abriu já aparece como Fade. O monitor desenha o efeito a partir daqui.
    Q_PROPERTY(QVariantMap activeTransition READ activeTransition NOTIFY activeTransitionChanged)
    // Os botões de transição, como TransitionsController::buttons (mesmo formato).
    Q_PROPERTY(QVariantList transitions READ transitionsForQml NOTIFY transitionsChanged)
    // A transição que o Quick Play usaria agora: a própria do input em preview ou o botão 1.
    // {name, kind, durationMs}. Hoje nenhuma tela lê: a regra fica aqui, coberta por
    // tst_transitionscontroller, para quem voltar a mostrar a próxima transição.
    Q_PROPERTY(QVariantMap quickPlayTransition READ quickPlayTransition NOTIFY quickPlayTransitionChanged)
    Q_PROPERTY(bool fadeToBlack READ fadeToBlack NOTIFY fadeToBlackChanged)
    // Transição automática em andamento: os botões de transição esperam ela acabar. Uma
    // transição manual parada no meio não bloqueia: CUT, Quick Play ou outra completam.
    Q_PROPERTY(bool busy READ busy NOTIFY transitioningChanged)
    // Onde desenhar a alça da T-bar: 0 = topo, 1 = base (ver TBar).
    Q_PROPERTY(double tbarHandle READ tbarHandle NOTIFY tbarHandleChanged)

public:
    SwitcherController(Engine *engine, const InputModel *inputs, TransitionsController *transitions,
                       QObject *parent = nullptr);

    // Estado inicial ao abrir um projeto. Não anima nada.
    void reset(InputId program, InputId preview);
    // O input foi removido: sai do program e do preview, e uma transição para ele é cancelada.
    void forgetInput(InputId input);

    InputId previewId() const { return m_previewId; }
    InputId programId() const { return m_programId; }
    InputId incomingId() const { return m_transitioning ? m_incomingId : NoInput; }
    bool transitioning() const { return m_transitioning; }
    double transitionPosition() const { return m_transitionPosition; }
    QString lastTransition() const { return m_last.name; }
    // A transição que de fato levou o program atual ao ar (Cut: duração 0). Um Stinger que caiu
    // para Fade (sem vídeo, arquivo sumido ou que não abriu) aparece como o Fade que rodou.
    const TransitionSpec &lastTransitionSpec() const { return m_lastAired; }
    QVariantMap activeTransition() const;
    // Há um botão com esse nome (ver TransitionButtonList::indexNamed)?
    bool hasTransition(const QString &name) const { return m_transitions->indexNamed(name).has_value(); }
    QVariantMap quickPlayTransition() const { return m_quickPlayShown; }
    bool fadeToBlack() const { return m_fadeToBlack; }
    bool busy() const { return m_transitioning && m_drive == Drive::Automatic; }
    double tbarHandle() const;

    Q_INVOKABLE void selectPreview(int inputId);
    Q_INVOKABLE void cut();
    Q_INVOKABLE void quickPlay();
    // Um Fade com essa duração, qualquer que seja a configuração dos botões (função Fade da API,
    // como no vMix).
    void fade(int durationMs);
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
    void activeTransitionChanged();
    void transitionsChanged();
    void quickPlayTransitionChanged();
    void fadeToBlackChanged();
    void tbarHandleChanged();

private:
    // Automatic: o motor anima e avisa o fim. Manual: a T-bar dita a posição e o fim.
    enum class Drive { Automatic, Manual };

    static constexpr int NoButton = -1;

    // Uma transição escolhida: o nome exibido, a configuração e de qual botão veio.
    struct Choice
    {
        QString name;
        TransitionSpec spec;
        int button = NoButton;
    };

    QVariantList transitionsForQml() const { return m_transitions->buttonsForQml(); }
    Choice buttonChoice(int index) const;
    Choice quickPlayChoice() const;
    Choice tbarChoice() const;
    void begin(const Choice &choice, Drive drive);
    void finish();
    void completeManual();
    void cancelManual();
    void setPosition(double position);
    void setLast(const Choice &choice);
    void onEngineFallback();
    void onButtonsChanged();
    void refreshQuickPlayTransition();

    QPointer<Engine> m_engine;
    const InputModel *m_inputs = nullptr;
    TransitionsController *m_transitions = nullptr;

    InputId m_previewId = NoInput;
    InputId m_programId = NoInput;
    InputId m_incomingId = NoInput;
    bool m_transitioning = false;
    Drive m_drive = Drive::Automatic;
    TransitionSpec m_active; // o que o motor está rodando (Stinger sem vídeo já virou Fade)
    double m_transitionPosition = 0.0;
    Choice m_last;
    TransitionSpec m_lastAired = TransitionSpec::cut();
    QVariantMap m_quickPlayShown;
    bool m_fadeToBlack = false;
    TBar m_tbar;
    bool m_tbarLatched = false; // completou neste gesto; espera soltar a alça
};

} // namespace fourclip
