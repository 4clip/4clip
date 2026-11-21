#pragma once

namespace take::plugin::sdk {

// A porta que o Take reservou em 127.0.0.1 para o servidor local deste plugin (permissão
// "localServer" no plugin.json); 0 sem a permissão. É a única porta que o Take aceita em
// PluginHost::setInputWebPage: abra o servidor nela (QHostAddress::LocalHost).
int localServerPort();

} // namespace take::plugin::sdk
