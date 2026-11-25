#pragma once

class QSettings;

namespace airo::LegacyPluginDefaults {

// Até a 0.1.2 o Placar começava ativo (o modelo "Evento esportivo" contava com ele) e o registro
// de plugins não grava o padrão da primeira vez: quem nunca mexeu em Configurações › Plugins tinha
// o Placar ligado só por esse padrão. Agora ele começa desligado como os outros; para não desligar
// o placar de quem já usa o Airo, grava "ativo" quando não há escolha guardada e o Airo já abriu
// antes (as boas-vindas foram vistas). Instalação nova e escolha guardada: nada muda. Roda uma
// vez só: grava uma marca na primeira abertura desta versão, para que a instalação nova, depois
// de ver as boas-vindas, não seja tomada por usuário antigo. Chame antes de
// PluginRegistry::activateSaved().
void keepPlacarActive(QSettings &settings);

} // namespace airo::LegacyPluginDefaults
