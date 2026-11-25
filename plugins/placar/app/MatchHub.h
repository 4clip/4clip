#pragma once

#include "ClockSource.h"
#include "ClockTicker.h"
#include "InputBinding.h"
#include "MatchEditor.h"
#include "ResumeFlow.h"
#include "ScoreboardEvents.h"
#include "ScoreboardOutput.h"

#include <QObject>
#include <QVariantMap>

#include <functional>
#include <memory>

namespace fourclip::plugin {
class PluginHost;
}

namespace fourclip::placar {

// O jogo do preset e os inputs Placar que o mostram. Um jogo só, compartilhado por todos os
// inputs Placar (a barra no overlay e a tela cheia do intervalo andam juntas, cada uma com o seu
// visual). Cada mudança (commit) soma 1 à revisão, grava o jogo em todos os inputs (preset),
// redesenha (página ou PNG), escreve a linha do cartão, publica o "scoreboard" do state da API e,
// quando é o caso, o evento scoreboard.changed. O relógio corre sozinho entre os commits: o tique
// (ClockTicker) só para o regressivo em 0:00 e manda o PNG novo de cada segundo sem página.
// A retomada (recovery.json e o aviso ao abrir o preset) é do ResumeFlow; o hub só aplica o
// passo que ele devolve. A saída e a retomada chegam prontas (Parts), montadas pelo PlacarPlugin.
class MatchHub : public QObject
{
    Q_OBJECT

public:
    using ResumeChoice = ResumeFlow::Choice;

    struct Parts
    {
        std::unique_ptr<ScoreboardOutput> output;
        std::unique_ptr<ResumeFlow> resume;
    };

    MatchHub(plugin::PluginHost *host, Parts parts, ClockSource clock, QObject *parent = nullptr);
    ~MatchHub() override;

    bool hasMatch() const { return m_hasMatch; }
    const Match &match() const { return m_editor.match(); }
    bool canUndo() const { return m_editor.canUndo(); }
    qint64 nowMs() const { return m_editor.nowMs(); }
    // O jogo pronto para desenhar agora, com os textos no idioma atual.
    ScoreboardView view() const;
    bool hasInputs() const { return !m_bindings.isEmpty(); }
    bool contains(InputId input) const { return m_bindings.contains(input); }
    // O input das ações: o pedido, se for Placar; sem input, o Placar no ar, senão o primeiro.
    InputId targetOf(InputId input) const;

    // Os inputs do plugin mudaram (PluginHost): refaz os vínculos e escolhe o jogo.
    void syncInputs();
    // Ações (atalhos, gatilhos, cartão, API). false: sem input Placar ou nada mudou.
    bool runAction(const QString &actionId, InputId input);
    bool runActionWith(const QString &actionId, InputId input, const QVariantMap &params);
    // Uma operação do controlador; false sem jogo ou se nada mudou.
    bool edit(const std::function<Change(MatchEditor &)> &operation);
    ScoreboardLook lookOf(InputId input) const { return m_bindings.lookOf(input); }
    void setLook(InputId input, const ScoreboardLook &look);
    // {layout, corner} de cada input Placar, pelo id em texto (o QML lê o deste input).
    QVariantMap looks() const;
    // Aviso de retomada ({kind, text, primary, secondary}; vazio: nenhum). Some ao responder ou
    // ao mexer no jogo.
    QVariantMap resumeNotice() const { return m_resume->notice(); }
    bool hasResumeNotice() const { return m_resume->hasNotice(); }
    // Newer: usar o mais novo / manter o do preset; Running: continuar parado / pôr o tempo
    // parado. Nenhum dos dois põe o relógio para correr. false: sem aviso.
    bool resolveResume(ResumeChoice choice);
    // Batida do ClockTicker (os testes chamam à mão).
    void tick();
    // O idioma mudou: redesenha com os textos novos, sem mudar o jogo.
    void retranslate();

signals:
    void changed();      // jogo, inputs ou textos
    void clockTicked();  // o segundo mostrado virou
    void looksChanged(); // o visual de algum input (ou os inputs) mudou
    void resumeNoticeChanged();

private:
    void loadGame();
    void startGame(const Match &game);
    void release();
    void commit(Change change);
    void saveStates();
    void redrawAll(const ScoreboardView &scoreboard);
    void publishState(const ScoreboardView &scoreboard);
    void updateTicker();
    qint64 shownSecond() const;
    void useGame(const QVariantMap &game);

    plugin::PluginHost *m_host = nullptr;
    MatchEditor m_editor;
    std::unique_ptr<ScoreboardOutput> m_output;
    std::unique_ptr<ResumeFlow> m_resume;
    ScoreboardEvents m_events;
    InputBindings m_bindings;
    ClockTicker m_ticker;
    QVariantMap m_gameMap; // o `game` gravado nos inputs (o do último commit ou o lido do preset)
    bool m_hasMatch = false;
    qint64 m_shownSecond = -1;
};

} // namespace fourclip::placar
