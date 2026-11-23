#pragma once

#include <QString>

namespace take::plugincommon {

// Texto de busca local dos plugins (títulos, letras, livros da Bíblia).
namespace SearchText {

// "Ó, Graça!" → "o graca": minúsculas, sem acentos, pontuação vira espaço.
QString normalize(const QString &text);

} // namespace SearchText

} // namespace take::plugincommon
