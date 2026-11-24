#pragma once

#include <QString>

namespace airo::plugin::packages {

// Nome da plataforma no manifesto do pacote ("platforms") e no catálogo da loja.
namespace PluginPlatform {

// "macos-arm64" | "macos-x64" | "windows-x64" | "linux-x64" | "linux-arm64"; vazio se o Airo
// foi compilado para algo fora dessa lista (nenhum pacote serve).
QString current();

} // namespace PluginPlatform

} // namespace airo::plugin::packages
