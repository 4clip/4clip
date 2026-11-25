#pragma once

#include <QString>

namespace fourclip::plugin::packages {

// Nome da plataforma no manifesto do pacote ("platforms") e no catálogo da loja.
namespace PluginPlatform {

// "macos-arm64" | "macos-x64" | "windows-x64" | "linux-x64" | "linux-arm64"; vazio se o 4clip
// foi compilado para algo fora dessa lista (nenhum pacote serve).
QString current();

} // namespace PluginPlatform

} // namespace fourclip::plugin::packages
