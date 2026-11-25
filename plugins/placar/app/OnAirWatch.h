#pragma once

#include "InputId.h"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>

#include <functional>

namespace fourclip::plugin {
class PluginHost;
}

namespace fourclip::placar {

// "No ar agora" da janela Placar: os nomes dos inputs Placar que a transmissão mostra (program e
// overlays, na ordem do PluginHost::inputsLive; o preview não conta, como no vermelho de "no ar"
// do resto do 4clip). O 4clip não avisa o plugin quando o program muda,
// então, como o VersionsPanel da Bíblia, olha uma vez por segundo, e só enquanto a janela está
// aberta (setActive). O texto só muda (changed) quando muda de fato.
class OnAirWatch : public QObject
{
    Q_OBJECT

public:
    static constexpr int CheckMs = 1000;

    // `isScoreboard`: o input é um Placar do jogo (MatchHub::contains).
    OnAirWatch(plugin::PluginHost *host, std::function<bool(InputId)> isScoreboard, QObject *parent = nullptr);

    // "No ar: Placar, Placar tela cheia" ou "Fora do ar".
    QString text() const;
    bool any() const { return !m_names.isEmpty(); }
    void setActive(bool active);
    // Confere agora (o timer chama; os testes também).
    void check();

signals:
    void changed();

private:
    QStringList namesOnAir() const;

    plugin::PluginHost *m_host = nullptr;
    std::function<bool(InputId)> m_isScoreboard;
    QTimer m_timer;
    QStringList m_names;
};

} // namespace fourclip::placar
