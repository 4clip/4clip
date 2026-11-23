#pragma once

#include <QObject>
#include <QPointer>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

namespace take::placar {

class MatchHub;

// O `controller` do QML do Placar (formulário; aba e janela na etapa sb-telas): o jogo do preset
// em tipos simples (pronto para virar réplica de um plugin em processo separado) e as operações,
// que só repassam ao MatchHub. Tudo o que vem do QML é validado (lado, índice, texto do relógio,
// id de input); comando inválido não muda nada e devolve false. Textos traduzidos no C++ (período,
// esportes, cores) avisam também em languageChanged. Sem modelos de lista: as listas são curtas e
// mudam juntas. A API é larga por ser a fachada do QML; regra nenhuma mora aqui.
class ScoreboardController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool hasMatch READ hasMatch NOTIFY matchChanged)
    Q_PROPERTY(QString sport READ sport NOTIFY matchChanged)
    Q_PROPERTY(QVariantMap setup READ setup NOTIFY matchChanged)
    Q_PROPERTY(QVariantMap home READ home NOTIFY matchChanged)
    Q_PROPERTY(QVariantMap away READ away NOTIFY matchChanged)
    Q_PROPERTY(QVariantList pointButtons READ pointButtons NOTIFY matchChanged)
    Q_PROPERTY(QString periodLabel READ periodLabel NOTIFY matchChanged)
    Q_PROPERTY(int periodIndex READ periodIndex NOTIFY matchChanged)
    Q_PROPERTY(QVariantList periods READ periods NOTIFY matchChanged)
    Q_PROPERTY(bool hasClock READ hasClock NOTIFY matchChanged)
    Q_PROPERTY(bool clockRunning READ clockRunning NOTIFY matchChanged)
    // Muda com o jogo e a cada segundo do relógio correndo.
    Q_PROPERTY(QString clockText READ clockText NOTIFY clockTextChanged)
    Q_PROPERTY(bool allowsAddedTime READ allowsAddedTime NOTIFY matchChanged)
    Q_PROPERTY(int added READ added NOTIFY matchChanged)
    Q_PROPERTY(QVariantList setScores READ setScores NOTIFY matchChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY matchChanged)
    Q_PROPERTY(QVariantList sportOptions READ sportOptions NOTIFY languageChanged)
    Q_PROPERTY(QVariantList teamColors READ teamColors NOTIFY languageChanged)

public:
    explicit ScoreboardController(MatchHub *hub, QObject *parent = nullptr);

    bool hasMatch() const;
    QString sport() const;
    QVariantMap setup() const;
    QVariantMap home() const;
    QVariantMap away() const;
    QVariantList pointButtons() const;
    QString periodLabel() const;
    int periodIndex() const;
    QVariantList periods() const;
    bool hasClock() const;
    bool clockRunning() const;
    QString clockText() const;
    bool allowsAddedTime() const;
    int added() const;
    QVariantList setScores() const;
    bool canUndo() const;
    QVariantList sportOptions() const;
    QVariantList teamColors() const;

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
    // {layout, corner} do input; vazio se não é um input Placar.
    Q_INVOKABLE QVariantMap inputLook(int inputId) const;
    Q_INVOKABLE void setInputLook(int inputId, const QString &layout, const QString &corner);

    // Formulário "Adicionar input": há jogo? quais times? (ControllerMaps::draftInfo)
    Q_INVOKABLE QVariantMap draftInfo() const;
    // Padrões do esporte `sportKey` ({sport, periodMinutes, direction, bestOf, periods}).
    Q_INVOKABLE QVariantMap sportDefaults(const QString &sportKey) const;
    Q_INVOKABLE QString setupHint(const QVariantMap &values) const;
    // "#d92d20", "d92d20" → "#D92D20"; vazio se não é uma cor.
    Q_INVOKABLE QString normalizedColor(const QString &text) const;

    // O idioma mudou (PlacarPlugin::retranslate).
    void retranslate();

signals:
    void matchChanged();
    void clockTextChanged();
    void languageChanged();

private:
    QPointer<MatchHub> m_hub;
};

} // namespace take::placar
