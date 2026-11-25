#pragma once

#include <QObject>
#include <QTimer>

#include <chrono>
#include <functional>

namespace fourclip::meuhinario {

// Sincronização automática: chama tick a cada intervalo, enquanto existir. Não sabe o que é
// sincronizar; quem cria passa AccountService::sync, que já ignora a chamada sem conta e com
// uma rodada em andamento.
class SyncSchedule : public QObject
{
    Q_OBJECT

public:
    static constexpr std::chrono::minutes DefaultInterval{15};

    SyncSchedule(std::chrono::milliseconds interval, std::function<void()> tick, QObject *parent = nullptr);

private:
    QTimer m_timer;
    std::function<void()> m_tick;
};

} // namespace fourclip::meuhinario
