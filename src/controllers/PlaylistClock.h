#pragma once

#include <QObject>
#include <QTimer>

namespace fourclip {

// Tempo do item que a Playlist pôs no ar: conta, pausa sem perder o que falta e retoma.
// Avisa `finished` quando o tempo acaba. O progresso (0..1) é para a barra do cartão no ar.
class PlaylistClock : public QObject
{
    Q_OBJECT

public:
    explicit PlaylistClock(QObject *parent = nullptr);

    void start(int durationMs);
    void pause();
    void resume();
    void stop();

    bool running() const { return m_timer.isActive(); }
    bool paused() const { return m_pausedRemainingMs >= 0; }
    // O que falta do item; 0 parado.
    int remainingMs() const;
    double progress() const;

signals:
    void finished();

private:
    QTimer m_timer;
    int m_totalMs = 0;
    int m_pausedRemainingMs = -1; // >= 0 enquanto pausado
};

} // namespace fourclip
