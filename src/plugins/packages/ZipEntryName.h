#pragma once

#include <QString>

namespace fourclip::plugin::packages {

// Regras para o nome de uma entrada de zip que vai virar arquivo no disco. Recusa tudo o que
// poderia escrever fora da pasta de destino (zip-slip) ou colidir com outra entrada.
namespace ZipEntryName {

bool isSafe(const QString &name);
// Chave para achar duplicados como o sistema de arquivos os veria: sem diferença de
// maiúsculas (APFS e NTFS não distinguem) nem de normalização Unicode, sem a barra final.
QString collisionKey(const QString &name);

} // namespace ZipEntryName

} // namespace fourclip::plugin::packages
