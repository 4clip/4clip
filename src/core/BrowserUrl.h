#pragma once

#include <QString>
#include <QUrl>

namespace fourclip {

// O endereço de um input Navegador: o que o operador digita vira uma URL http, https ou
// file. Regras num lugar só (formulário, motor, API).
namespace BrowserUrl {

// O endereço como o motor abre: "localhost:3000" vira http://localhost:3000 e um caminho
// absoluto (/Users/.../placar.html) vira file://. Inválido se não dá para entender.
QUrl resolved(const QString &typed);

// Vazio quando a página abre; senão, o motivo para o operador (endereço vazio, um [PORTA] do
// atalho pronto ainda por trocar, esquema que não é http/https/file, sem servidor, arquivo
// que não existe).
QString problem(const QString &typed);

// Para o cartão e a prévia: "localhost:3000", "placar.html". Vazio sem endereço válido.
QString label(const QString &typed);

// Arquivo deste computador (file://): o caminho local; vazio nos endereços da rede.
QString localFile(const QString &typed);

} // namespace BrowserUrl
} // namespace fourclip
