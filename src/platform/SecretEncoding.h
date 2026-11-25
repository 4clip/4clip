#pragma once

#include <QByteArray>
#include <QString>

#include <optional>

namespace airo::SecretEncoding {

// Regras comuns aos cofres do sistema, separadas da API de cada um para ter teste em qualquer
// sistema: nome do item, rótulo e como o texto vira bytes.

// Nome do item no cofre do Windows ("Airo/api/token"). Único por serviço e chave.
QString targetName(const QString &service, const QString &key);

// Rótulo que o usuário vê no gerenciador de senhas ("Airo: api/token").
QString label(const QString &service, const QString &key);

// Texto em UTF-8; vazio (nullopt) quando passa de `maxBytes`, o limite do cofre.
std::optional<QByteArray> encode(const QString &value, qsizetype maxBytes);

// Bytes em UTF-8 de volta para texto. `bytes` nulo ou `size` zero dão texto vazio.
QString decode(const void *bytes, qsizetype size);

} // namespace airo::SecretEncoding
