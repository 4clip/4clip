#pragma once

#include "RecoveryStore.h"
#include "ResumeNotice.h"

#include <QObject>
#include <QVariantMap>

#include <memory>

namespace fourclip::placar {

// A retomada do jogo (docs/plugins/PLACAR.md, seção 6.3), fora do MatchHub: guarda cada commit no
// recovery.json (RecoveryStore), escolhe o aviso ao abrir um preset (ResumeNotice) e traduz a
// resposta do operador no passo que o hub aplica ao jogo. Não mexe no jogo: só diz o que fazer.
class ResumeFlow : public QObject
{
    Q_OBJECT

public:
    // As duas respostas do aviso, na ordem dos botões (a primeira é a principal).
    enum class Choice { Primary, Secondary };

    // O que o hub faz depois de uma resposta.
    struct Step
    {
        enum class Kind {
            None,        // sem aviso em aberto
            Done,        // respondido; o jogo fica como está
            UseGame,     // carregar `game` (o mais novo deste computador) e depois askAboutClock
            AdjustClock, // mexer no relógio mostrado em `clockDeltaMs` (o Desfazer volta)
        };
        Kind kind = Kind::None;
        QVariantMap game;
        qint64 clockDeltaMs = 0;
    };

    explicit ResumeFlow(std::unique_ptr<RecoveryStore> store, QObject *parent = nullptr);

    // Preset aberto com `presetGame`: o mais novo deste computador, senão o relógio que corria.
    void open(const QVariantMap &presetGame, qint64 wallMs);
    // Cada mudança do jogo vai ao recovery.json e responde ao aviso em aberto.
    void record(const QVariantMap &game, qint64 wallMs);
    // Depois de usar o mais novo: a pergunta do relógio dele, se corria.
    void askAboutClock(const QVariantMap &game, qint64 wallMs);
    void clear();
    // `presetGame`: o jogo que está nos inputs. "Manter o do preset" o grava no recovery.json no
    // lugar do mais novo, para o aviso não voltar a cada abertura do preset.
    Step resolve(Choice choice, const QVariantMap &presetGame, qint64 wallMs);

    bool hasNotice() const { return m_offer.kind != ResumeOffer::Kind::None; }
    // {kind, text, primary, secondary} já traduzidos; vazio sem aviso.
    QVariantMap notice() const { return ResumeNotice::toMap(m_offer); }
    // O idioma mudou: o aviso em aberto tem textos novos.
    void retranslate();

signals:
    void noticeChanged();

private:
    void setOffer(const ResumeOffer &offer);

    std::unique_ptr<RecoveryStore> m_store;
    ResumeOffer m_offer; // Kind::None: nenhum aviso em aberto
};

} // namespace fourclip::placar
