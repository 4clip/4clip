#pragma once

#include "MediaPackPlan.h"

#include <QString>

#include <functional>

namespace fourclip {

// Cópia das mídias de um MediaPackPlan, síncrona (o MediaPackJob a roda fora da thread da
// interface). Cada arquivo vai primeiro para "<destino>.part" e só é renomeado inteiro: um erro
// ou um cancelamento no meio nunca deixa um arquivo pela metade com o nome final. A cópia leva
// a data do original, para a próxima vez saber que já está lá.
namespace MediaCopier {

enum class Result { Done, Cancelled, Failed };

inline constexpr qint64 ChunkBytes = 4 * 1024 * 1024;
inline constexpr auto PartSuffix = ".part";

// Chamado a cada pedaço copiado; devolver false cancela.
using Progress = std::function<bool(qint64 copiedBytes, qint64 totalBytes)>;

Result copy(const MediaPackPlan &plan, const Progress &progress, QString *error);

} // namespace MediaCopier
} // namespace fourclip
