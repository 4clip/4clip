#pragma once

namespace airo::plugin::sdk {

// A porta que o Airo reservou em 127.0.0.1 para o servidor local deste plugin (permissão
// "localServer" no plugin.json); 0 sem a permissão. É a única porta que o Airo aceita em
// PluginHost::setInputWebPage: abra o servidor nela (QHostAddress::LocalHost).
int localServerPort();

} // namespace airo::plugin::sdk
