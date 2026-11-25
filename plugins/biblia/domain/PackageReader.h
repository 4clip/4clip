#pragma once

#include "BiblePackage.h"

#include <QByteArray>
#include <QString>

#include <optional>

namespace fourclip::biblia {

// Lê o pacote de uma versão (GET /api/v1/bible/versions/{id}/package) com as mesmas regras do
// BibleLibrary::validatePackage do servidor: schema_version 1; só as chaves schema_version,
// version e books; id da versão [a-z0-9-]{1,64}; nome e sigla preenchidos; 1 a 200 livros com
// id [A-Z0-9]{3,16} sem repetir e só id, name e chapters; capítulos numerados de 1 a 200, com 1 a
// 300 registros; registro só com number, end e text, number maior que o end do anterior,
// end ≥ number, até 300, texto sem caracteres de controle (exceto tab e quebras de linha).
// Campos extras de `version` (licença, atribuição, source_sha256) são ignorados.
//
// Diferença do servidor: o QJsonObject não guarda a ordem das chaves, então os capítulos são
// ordenados pelo número em vez de recusados quando vêm fora de ordem (número repetido, como
// "1" e "01", é recusado).
namespace PackageReader {

// std::nullopt se o pacote não passa; `problem` (opcional) recebe o motivo, para o log.
std::optional<BiblePackage> read(const QByteArray &json, QString *problem = nullptr);

} // namespace PackageReader

} // namespace fourclip::biblia
