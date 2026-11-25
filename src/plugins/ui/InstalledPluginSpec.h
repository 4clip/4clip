#pragma once

#include "ExternalPluginSpec.h"
#include "InstalledPlugins.h"

namespace fourclip {

// O que o ExternalPlugin precisa para iniciar um plugin instalado: o manifesto do pacote
// convertido para o contrato (com os eventos, para o PluginContext aceitar publishEvent), as
// ações e os tipos de input declarados (o processo só registra esses), o executável da
// plataforma e a pasta da versão ativa.
ExternalPluginSpec specFor(const plugin::packages::InstalledPlugin &installed);

} // namespace fourclip
