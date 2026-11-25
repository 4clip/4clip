#pragma once

#include <QString>
#include <QStringList>
#include <QVariantList>

namespace fourclip {

// Permissões de um plugin instalado (plugin.json, "permissions") em linguagem simples, para o
// diálogo de instalação, a lista de instalados e a página da loja. Traduzidas na hora da
// chamada: quem guarda o texto precisa pedir de novo quando o idioma muda.
namespace PluginPermissions {

// "network:meuhinario.com.br" → "Internet: só meuhinario.com.br". Desconhecida volta crua:
// o operador vê exatamente o que o pacote pede.
QString describe(const QString &permission);
// [{permission, text}], na ordem do manifesto.
QVariantList describeAll(const QStringList &permissions);

} // namespace PluginPermissions

} // namespace fourclip
