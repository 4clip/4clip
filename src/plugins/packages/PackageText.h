#pragma once

#include <QCoreApplication>

namespace take::plugin::packages {

// Contexto de tradução único ("PluginPackage") para as mensagens dos pacotes: elas chegam ao
// operador pela tela de instalação. Uso: PackageText::tr("...").
class PackageText
{
    Q_DECLARE_TR_FUNCTIONS(PluginPackage)
};

} // namespace take::plugin::packages
