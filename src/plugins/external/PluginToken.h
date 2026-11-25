#pragma once

#include <QByteArray>

namespace fourclip::PluginToken {

// Token de uma vez para o canal de um plugin: TokenBytes bytes aleatórios do sistema, em hex.
QByteArray generate();
// Compara em tempo constante (não revela quantos bytes iniciais acertaram).
bool matches(const QByteArray &expected, const QByteArray &received);

} // namespace fourclip::PluginToken
