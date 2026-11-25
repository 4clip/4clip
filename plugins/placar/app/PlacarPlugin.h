#pragma once

#include "FourclipPlugin.h"

#include <QObject>
#include <QPointer>

#include <memory>

namespace fourclip::placar {

class MatchHub;
class OnAirWatch;
class ScoreboardController;
class ScoreboardDraftPreview;

// Plugin Placar (vem com o 4clip e começa desligado, como os outros): input com times, pontos,
// períodos e cronômetro, para jogos e campeonatos. Todos os inputs Placar do preset mostram o
// mesmo jogo (MatchHub). Desenho em docs/plugins/PLACAR.md.
class PlacarPlugin final : public plugin::FourclipPlugin
{
public:
    static inline const QString Id = QStringLiteral("io.fourclip.placar");
    static inline const QString ScoreboardType = QStringLiteral("scoreboard");

    PlacarPlugin();
    ~PlacarPlugin() override;

    plugin::Manifest manifest() const override;
    void activate(plugin::PluginHost &host) override;
    void deactivate() override;
    void inputsChanged() override;
    bool runAction(const QString &actionId, InputId input) override;
    // As com parâmetro (placar.setScore…) leem `team` e `value`; parâmetros a mais numa ação que
    // não os usa são ignorados.
    bool runActionWith(const QString &actionId, InputId input, const QVariantMap &params) override;
    bool showDraft(const plugin::Draft &draft) override;
    void clearDraft() override;
    void retranslate() override;

private:
    void registerAll();
    void registerActions();

    plugin::PluginHost *m_host = nullptr;
    std::unique_ptr<QObject> m_root; // dono de tudo o que vive enquanto o plugin está ativo
    QPointer<MatchHub> m_hub;
    QPointer<ScoreboardDraftPreview> m_draft;
    QPointer<OnAirWatch> m_onAir;
    QPointer<ScoreboardController> m_controller;
};

} // namespace fourclip::placar
