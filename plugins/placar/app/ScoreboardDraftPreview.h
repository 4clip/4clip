#pragma once

#include "FrameFiles.h"
#include "InputBinding.h"
#include "PluginTypes.h"
#include "ScoreboardView.h"

#include <QJsonObject>
#include <QObject>
#include <QPointer>

#include <optional>

namespace fourclip::plugin {
class PluginHost;
}

namespace fourclip::placar {

class MatchHub;

// Prévia do "Adicionar input" de um input Placar (FourclipPlugin::showDraft): o quadro que ele
// mostraria ao ser adicionado, no visual do rascunho (barra e canto, ou tela cheia). Com jogo no
// preset, o jogo de agora (o input novo vai mostrar o mesmo); sem jogo, um jogo novo com o
// esporte e os times do formulário, 0 × 0. Só lê: nunca cria jogo nem mexe nos inputs. Quadro
// PNG (FrameFiles, pasta própria) também com obs-browser; quadro igual ao último não é regravado.
class ScoreboardDraftPreview : public QObject
{
    Q_OBJECT

public:
    ScoreboardDraftPreview(plugin::PluginHost *host, const MatchHub *hub, const QString &framesDir,
                           QObject *parent = nullptr);

    void show(const plugin::Draft &draft);
    void clear();

private:
    void draw();
    ScoreboardView viewOfDraft() const;

    plugin::PluginHost *m_host = nullptr;
    QPointer<const MatchHub> m_hub; // de outro dono (o PlacarPlugin)
    plugincommon::FrameFiles m_frames;
    int m_draftId = 0; // 0: nenhum rascunho
    InputBinding m_binding;
    std::optional<QJsonObject> m_drawn; // o que foi desenhado por último (mensagem da página)
};

} // namespace fourclip::placar
