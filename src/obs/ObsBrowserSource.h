#pragma once

#include "BrowserSource.h"

#include <QString>

#include <obs.hpp>

namespace fourclip {

// A fonte de navegador da libobs (browser_source do obs-browser, com o Chromium Embedded
// Framework) de um input Navegador ou da página de um input de plugin. Só existe nos pacotes
// que levam o obs-browser (fourclip_bundle_obs_browser); sem ele, `available` é false.
namespace ObsBrowserSource {

bool available();

// O som sempre passa pela libobs ("reroute_audio"): sem isso o CEF tocaria direto na saída
// do sistema. Com "Áudio da página" desligado, a fonte fica muda. A página só desenha enquanto
// a fonte está "showing": no program, ou no que o 4clip mostra fora dele (ObsShownInputs).
OBSSourceAutoRelease create(const BrowserSource &page, const QString &name);
void update(obs_source_t *source, const BrowserSource &page);

bool isBrowser(obs_source_t *source);
// Recarrega sem cache (o botão "refreshnocache" das propriedades do obs-browser): a mesma
// fonte, então o input no ar não pisca para o preto. Sem efeito em outras fontes.
void reload(obs_source_t *source);

// CSS aplicado por cima da página: fundo transparente ou branco, zoom e o CSS do operador.
QString css(const BrowserSource &page);

} // namespace ObsBrowserSource
} // namespace fourclip
