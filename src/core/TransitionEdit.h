#pragma once

#include "Transition.h"

#include <QString>
#include <QVariant>

namespace fourclip {

// Edição de uma transição campo a campo, com o mesmo vocabulário em todas as telas
// (botões do painel em Configurações › Transições e a transição própria de um input).
//
// Campos: kind ("Fade"...), durationMs, wipeDirection ("left"...), video e audio (caminho ou URL
// file://; vazio tira o arquivo), cutPoint, cutPointUnit ("ms" | "percent").
namespace TransitionEdit {

// `spec` com o campo trocado e normalizado. Campo ou valor desconhecido: `spec` sem mudança.
// Sair de Cut devolve uma duração usável; o resto (vídeo do stinger...) fica guardado para quem
// voltar ao tipo anterior.
TransitionSpec apply(const TransitionSpec &spec, const QString &field, const QVariant &value);

// Caminho local a partir de um caminho ou de uma URL file:// (seletor de arquivo do QML).
QString localPath(const QString &pathOrUrl);

} // namespace TransitionEdit
} // namespace fourclip
