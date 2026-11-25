#pragma once

#include "PluginLog.h"

#include <QObject>
#include <QStringList>

namespace fourclip {

// Estado do processo de um plugin externo, para a tela de plugins: em que pé está, quantas
// vezes reiniciou, por que parou e as últimas linhas que ele escreveu.
class ExternalPluginStatus : public QObject
{
    Q_OBJECT
    Q_PROPERTY(State state READ state NOTIFY stateChanged)
    Q_PROPERTY(int restarts READ restarts NOTIFY stateChanged)
    Q_PROPERTY(QString failureReason READ failureReason NOTIFY stateChanged)
    Q_PROPERTY(QStringList log READ log NOTIFY logChanged)

public:
    enum class State { Stopped, Starting, Running, Restarting, Failed };
    Q_ENUM(State)

    enum class Failure { None, TooManyCrashes, FailedToStart };
    Q_ENUM(Failure)

    explicit ExternalPluginStatus(QObject *parent = nullptr);

    State state() const { return m_state; }
    int restarts() const { return m_restarts; }
    Failure failure() const { return m_failure; }
    QString failureReason() const;
    QStringList log() const { return m_log.lines(); }

    // Começo de uma ativação: zera reinícios e falha.
    void begin();
    void setState(State state);
    void countRestart();
    void fail(Failure failure);
    void appendOutput(const QByteArray &chunk);
    void flushOutput();
    // O idioma mudou: o motivo da falha é traduzido na leitura.
    void retranslate();

signals:
    void stateChanged();
    void logChanged();

private:
    State m_state = State::Stopped;
    int m_restarts = 0;
    Failure m_failure = Failure::None;
    PluginLog m_log;
};

} // namespace fourclip
