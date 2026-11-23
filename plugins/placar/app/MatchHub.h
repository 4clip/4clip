#pragma once

#include "ClockSource.h"
#include "ClockTicker.h"
#include "InputBinding.h"
#include "MatchEditor.h"
#include "RecoveryStore.h"
#include "ResumeNotice.h"
#include "ScoreboardEvents.h"
#include "ScoreboardOutput.h"

#include <QObject>
#include <QVariantMap>

#include <functional>

namespace take::plugin {
class PluginHost;
}

namespace take::placar {

// O jogo do preset e os inputs Placar que o mostram. Um jogo só, compartilhado por todos os
// inputs Placar (a barra no overlay e a tela cheia do intervalo andam juntas, cada uma com o seu
// visual). Cada mudança (commit) soma 1 à revisão, grava o jogo em todos os inputs (preset),
// redesenha (página ou PNG), escreve a linha do cartão, publica o "scoreboard" do state da API e,
// quando é o caso, o evento scoreboard.changed. O relógio corre sozinho entre os commits: o tique
// (ClockTicker) só para o regressivo em 0:00 e manda o PNG novo de cada segundo sem página.
// Cada commit também vai ao recovery.json (RecoveryStore); ao abrir um preset, o hub oferece a
// retomada (ResumeNotice) e o operador escolhe (resolveResume). Passa um pouco das ~200 linhas
// de referência por ser o único ponto que junta jogo, inputs, saída e retomada.
class MatchHub : public QObject
{
    Q_OBJECT

public:
    static inline const QString RecoveryFile = QStringLiteral("recovery.json");

    // As duas respostas do aviso de retomada, na ordem dos botões (a primeira é a principal).
    enum class ResumeChoice { Primary, Secondary };

    MatchHub(plugin::PluginHost *host, const QString &framesDir, ClockSource clock, QObject *parent = nullptr);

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
    // Aviso de retomada ({kind, text, primary, secondary}; vazio: nenhum). Some ao responder ou
    // ao mexer no jogo.
    QVariantMap resumeNotice() const { return ResumeNotice::toMap(m_offer); }
    bool hasResumeNotice() const { return m_offer.kind != ResumeOffer::Kind::None; }
    // Newer: usar o mais novo / manter o do preset; Running: continuar parado / somar o tempo
    // parado. Nenhum dos dois põe o relógio para correr. false: sem aviso.
    bool resolveResume(ResumeChoice choice);
    // Batida do ClockTicker (os testes chamam à mão).
    void tick();
    // O idioma mudou: redesenha com os textos novos, sem mudar o jogo.
    void retranslate();

signals:
    void changed();      // jogo, inputs ou textos
    void clockTicked();  // o segundo mostrado virou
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
    void setOffer(const ResumeOffer &offer);
    bool useNewer(const ResumeOffer &offer);
    bool addStoppedTime(const ResumeOffer &offer);

    plugin::PluginHost *m_host = nullptr;
    MatchEditor m_editor;
    ScoreboardOutput m_output;
    ScoreboardEvents m_events;
    InputBindings m_bindings;
    ClockTicker m_ticker;
    RecoveryStore m_recovery;
    ResumeOffer m_offer; // o aviso de retomada em aberto (Kind::None: nenhum)
    QVariantMap m_gameMap; // o `game` gravado nos inputs (o do último commit ou o lido do preset)
    bool m_hasMatch = false;
    qint64 m_shownSecond = -1;
};

} // namespace take::placar
