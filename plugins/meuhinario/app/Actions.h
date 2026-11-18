#pragma once

#include <QString>

// Ids das ações do plugin (contrato público: vão em atalhos e gatilhos dos presets).
namespace take::meuhinario::Actions {

inline const QString Next = QStringLiteral("meuhinario.next");
inline const QString Previous = QStringLiteral("meuhinario.previous");
inline const QString Present = QStringLiteral("meuhinario.present");
inline const QString Stop = QStringLiteral("meuhinario.stop");
inline const QString Toggle = QStringLiteral("meuhinario.toggle");
inline const QString NextHymn = QStringLiteral("meuhinario.nextHymn");
inline const QString PreviousHymn = QStringLiteral("meuhinario.previousHymn");
inline const QString First = QStringLiteral("meuhinario.first");
inline const QString OpenWindow = QStringLiteral("meuhinario.openWindow");

} // namespace take::meuhinario::Actions
