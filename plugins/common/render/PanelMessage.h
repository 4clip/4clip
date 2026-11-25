#pragma once

#include "PanelStyle.h"
#include "RenderOptions.h"
#include "Slide.h"

#include <QJsonObject>
#include <QString>

namespace fourclip::plugincommon {

// A mensagem `state` do panel.html do Meu Hinário (o contrato da prévia web, do desktop e da
// saída do vMix): o que a tela mostra agora. `session` e `revision` ficam com quem envia
// (PanelServer). Mesmas regras do desenho em QPainter (SlideRenderer): letra + referência,
// cor do refrão, lower third transparente, `appearance` só quando a configuração tem uma.
namespace PanelMessage {

// `backgroundPath`: o caminho /storage/... em que o servidor local serve o arquivo de fundo da
// configuração (vazio sem arquivo); só vai na mensagem quando a configuração usa a imagem.
QJsonObject state(const PresentationSetting &setting, const Slide &slide, const RenderOptions &options,
                  const QString &backgroundPath);

} // namespace PanelMessage
} // namespace fourclip::plugincommon
