#pragma once

#include "InputId.h"
#include "InputKind.h"

#include <QJsonValue>
#include <QString>

namespace fourclip {

class InputModel;

// Como a API se refere a inputs, igual à API do vMix:
//   "2"       posição na grade (1 = primeiro);
//   "Câmera"  nome exato do input;
//   "id:12"   o InputId estável (não muda ao reordenar a grade).
namespace ApiInputs {

// NoInput se a referência não aponta para nenhum input.
InputId resolve(const InputModel &inputs, const QString &reference);

// {id, number, name}; null para NoInput ou id que não existe.
QJsonValue reference(const InputModel &inputs, InputId id);

// "camera", "screen", "video", "plugin"... (nome do valor do enum, primeira letra minúscula).
QString kindKey(InputKind::Value kind);

} // namespace ApiInputs
} // namespace fourclip
