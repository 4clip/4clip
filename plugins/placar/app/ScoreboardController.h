#pragma once

#include "MatchTypes.h"

#include <QObject>
#include <QPointer>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

namespace fourclip::placar {

class MatchHub;
class OnAirWatch;

// O `controller` do QML do Placar (formulário, aba e janela Placar): o jogo do preset
// em tipos simples (pronto para virar réplica de um plugin em processo separado) e as operações,
// que só repassam ao MatchHub. Tudo o que vem do QML é validado (lado, índice, texto do relógio,
// id de input); comando inválido não muda nada e devolve false. Textos traduzidos no C++ (período,
// esportes, cores) avisam também em languageChanged. Sem modelos de lista: as listas são curtas e
// mudam juntas. A API é larga por ser a fachada do QML; regra nenhuma mora aqui. Também guarda
// se a janela Placar está aberta (só a tela decide mostrá-la) e liga o "No ar agora" a ela.
class ScoreboardController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool hasMatch READ hasMatch NOTIFY matchChanged)
    Q_PROPERTY(QString sport READ sport NOTIFY matchChanged)
    Q_PROPERTY(QVariantMap setup READ setup NOTIFY matchChanged)
    Q_PROPERTY(QVariantMap home READ home NOTIFY matchChanged)
    Q_PROPERTY(QVariantMap away READ away NOTIFY matchChanged)
    Q_PROPERTY(QVariantList pointButtons READ pointButtons NOTIFY matchChanged)
    // O que a tela pode fazer agora (regras do Match): +pontos, › e ‹. O −1 de cada time está em
    // home/away.canRemove.
    Q_PROPERTY(bool canChangePoints READ canChangePoints NOTIFY matchChanged)
    Q_PROPERTY(bool canGoNext READ canGoNext NOTIFY matchChanged)
    Q_PROPERTY(bool canGoBack READ canGoBack NOTIFY matchChanged)
    Q_PROPERTY(QString periodLabel READ periodLabel NOTIFY matchChanged)
    // "regular", "break", "extra", "shootout", "end" (o período atual; vazio sem jogo).
    Q_PROPERTY(QString periodKind READ periodKind NOTIFY matchChanged)
    Q_PROPERTY(int periodIndex READ periodIndex NOTIFY matchChanged)
    Q_PROPERTY(QVariantList periods READ periods NOTIFY matchChanged)
    Q_PROPERTY(bool hasClock READ hasClock NOTIFY matchChanged)
    Q_PROPERTY(bool clockRunning READ clockRunning NOTIFY matchChanged)
    // Muda com o jogo e a cada segundo do relógio correndo.
    Q_PROPERTY(QString clockText READ clockText NOTIFY clockTextChanged)
    Q_PROPERTY(bool allowsAddedTime READ allowsAddedTime NOTIFY matchChanged)
    Q_PROPERTY(int added READ added NOTIFY matchChanged)
    Q_PROPERTY(QVariantList setScores READ setScores NOTIFY matchChanged)
    Q_PROPERTY(bool usesSets READ usesSets NOTIFY matchChanged)
    // Pênaltis aparecem (no período deles ou depois, com algum gol).
    Q_PROPERTY(bool showsShootout READ showsShootout NOTIFY matchChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY matchChanged)
    Q_PROPERTY(QVariantList sportOptions READ sportOptions NOTIFY languageChanged)
    Q_PROPERTY(QVariantList teamColors READ teamColors NOTIFY languageChanged)
    // Limites do esporte e tempo (GameSetup): {minMinutes, maxMinutes, bestOfOptions, periodOptions}.
    Q_PROPERTY(QVariantMap setupLimits READ setupLimits CONSTANT)
    // {"<id do input>": {layout, corner}} de cada input Placar.
    Q_PROPERTY(QVariantMap looks READ looks NOTIFY looksChanged)
    // Formulário "Adicionar input": há jogo? quais times? (ControllerMaps::draftInfo)
    Q_PROPERTY(QVariantMap draftInfo READ draftInfo NOTIFY matchChanged)
    // {kind: "newer" | "running", text, primary, secondary}; vazio: nenhum aviso de retomada.
    Q_PROPERTY(QVariantMap resumeNotice READ resumeNotice NOTIFY resumeNoticeChanged)
    // "No ar: Placar" / "Fora do ar" (só é conferido com a janela aberta).
    Q_PROPERTY(QString onAirText READ onAirText NOTIFY onAirChanged)
    Q_PROPERTY(bool onAir READ onAir NOTIFY onAirChanged)
    Q_PROPERTY(bool windowOpen READ windowOpen WRITE setWindowOpen NOTIFY windowOpenChanged)

public:
    // `onAir` pode ser nulo (testes): o "No ar agora" fica "Fora do ar".
    ScoreboardController(MatchHub *hub, OnAirWatch *onAir, QObject *parent = nullptr);

    bool hasMatch() const;
    QString sport() const;
    QVariantMap setup() const;
    QVariantMap home() const;
    QVariantMap away() const;
    QVariantList pointButtons() const;
    bool canChangePoints() const;
    bool canGoNext() const;
    bool canGoBack() const;
    QString periodLabel() const;
    QString periodKind() const;
    int periodIndex() const;
    QVariantList periods() const;
    bool hasClock() const;
    bool clockRunning() const;
    QString clockText() const;
    bool allowsAddedTime() const;
    int added() const;
    QVariantList setScores() const;
    bool usesSets() const;
    bool showsShootout() const;
    bool canUndo() const;
    QVariantList sportOptions() const;
    QVariantList teamColors() const;
    QVariantMap setupLimits() const;
    QVariantMap looks() const;
    QVariantMap draftInfo() const;
    QVariantMap resumeNotice() const;
    QString onAirText() const;
    bool onAir() const;
    bool windowOpen() const { return m_windowOpen; }
    void setWindowOpen(bool open);

    // `side`: "home" ou "away"; outro texto é ignorado.
    Q_INVOKABLE bool addPoints(const QString &side, int delta);
    Q_INVOKABLE bool toggleClock();
    Q_INVOKABLE bool adjustClock(int deltaMs);
    // "32:10" ou segundos, como mostrado; false se não entende o texto.
    Q_INVOKABLE bool setClockText(const QString &text);
    Q_INVOKABLE bool addAdded(int delta);
    Q_INVOKABLE bool nextPeriod();
    Q_INVOKABLE bool previousPeriod();
    Q_INVOKABLE bool goToPeriod(int index);
    Q_INVOKABLE bool undo();
    Q_INVOKABLE bool reset();
    // Cor em hex ("#D92D20"); inválida mantém a atual.
    Q_INVOKABLE bool setTeam(const QString &side, const QString &name, const QString &shortName, const QString &color);
    // {sport, periodMinutes, direction, bestOf, periods}: zera o jogo (a confirmação é da tela).
    Q_INVOKABLE bool setSetup(const QVariantMap &values);
    // O jogo já começou (pontos, período, relógio): trocar o esporte pede confirmação. Lido na
    // hora do clique, porque o relógio andando não avisa.
    Q_INVOKABLE bool matchStarted() const;
    // `values` muda o esporte ou o tempo do jogo (o mesmo escolhido de novo: false, nada a zerar).
    Q_INVOKABLE bool changesSetup(const QVariantMap &values) const;
    // Resposta ao aviso de retomada: "primary" (botão principal) ou "secondary".
    Q_INVOKABLE bool resolveResume(const QString &choice);
    // {layout, corner} do input; vazio se não é um input Placar (o QML lê `looks`).
    QVariantMap inputLook(int inputId) const;
    Q_INVOKABLE void setInputLook(int inputId, const QString &layout, const QString &corner);

    // Padrões do esporte `sportKey` ({sport, periodMinutes, direction, bestOf, periods}).
    Q_INVOKABLE QVariantMap sportDefaults(const QString &sportKey) const;
    // Os campos que o esporte `sportKey` mostra ({periodMinutes, direction, bestOf, periods}).
    Q_INVOKABLE QVariantMap setupFields(const QString &sportKey) const;
    Q_INVOKABLE QString setupHint(const QVariantMap &values) const;
    // "#d92d20", "d92d20" → "#D92D20"; vazio se não é uma cor.
    Q_INVOKABLE QString normalizedColor(const QString &text) const;

    // O idioma mudou (PlacarPlugin::retranslate).
    void retranslate();

signals:
    void matchChanged();
    void clockTextChanged();
    void languageChanged();
    void resumeNoticeChanged();
    void onAirChanged();
    void windowOpenChanged();
    void looksChanged();

private:
    QVariantMap teamMap(Side side) const;

    QPointer<MatchHub> m_hub;
    QPointer<OnAirWatch> m_onAir;
    bool m_windowOpen = false;
};

} // namespace fourclip::placar
