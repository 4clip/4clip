#pragma once

#include "PanelStyle.h"
#include "RenderOptions.h"

#include <QString>

namespace fourclip::plugin {
class PluginHost;
}

namespace fourclip::plugincommon {

// Como o quadro PNG de um input sai para o host: na resolução do projeto (PluginHost::frameSize),
// nunca na de `options.size` (o motor estica o PNG no canvas: outro tamanho sairia borrado ou,
// noutra proporção, deformado), e, com fundo transparente, com a imagem de fundo já sem o preto
// (BlackAsAlpha). O quadro no ar (SlideOutput) e a prévia do "Adicionar input"
// (HymnDraftPreview) passam pela mesma regra, para a prévia sair igual ao program.
class FrameLook
{
public:
    // `framesDir`: pasta dos quadros; as imagens convertidas ficam em `<framesDir>/sem-preto`.
    FrameLook(const plugin::PluginHost *host, const QString &framesDir);

    // `options` no tamanho do projeto.
    RenderOptions sized(const RenderOptions &options) const;
    // A configuração como ela é desenhada com `options` (fundo transparente: a imagem sem o preto).
    PresentationSetting settingFor(const PresentationSetting &setting, const RenderOptions &options) const;

private:
    const plugin::PluginHost *m_host = nullptr;
    QString m_cacheDir;
};

} // namespace fourclip::plugincommon
