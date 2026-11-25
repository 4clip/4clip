#pragma once

#include <QByteArray>
#include <QMap>
#include <QString>

#include <optional>

namespace fourclip::plugin::packages {

// Hash do conteúdo de um pacote, assinado pela loja. É o sha256 de um texto com duas linhas
// por arquivo, ordenado pelos bytes UTF-8 do caminho:
//     <caminho>\n<sha256 do arquivo em hex minúsculo>\n
// O arquivo SIGNATURE fica de fora, assim como o .DS_Store que o Finder cria ao abrir a pasta
// instalada (não é instalado nem executado); pastas não entram. A mesma conta vale para o zip (ao abrir)
// e para a pasta instalada (ao carregar), o que detecta arquivos alterados depois.
namespace PackageDigest {

inline constexpr QLatin1StringView SignatureFile("SIGNATURE");
inline constexpr qsizetype Size = 32;

// O arquivo entra no hash (e, portanto, na instalação)?
bool covers(const QString &path);
QByteArray fileHash(const QByteArray &data);
// `fileHashes`: caminho relativo com "/" → sha256 cru do arquivo.
QByteArray compute(const QMap<QString, QByteArray> &fileHashes);
// Hash de cada arquivo da pasta; nullopt se houver link simbólico, arquivo especial ou erro de
// leitura (uma instalação legítima nunca tem).
std::optional<QMap<QString, QByteArray>> hashDirectory(const QString &directory);

} // namespace PackageDigest

} // namespace fourclip::plugin::packages
