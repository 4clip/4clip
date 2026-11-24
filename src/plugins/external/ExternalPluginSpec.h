#pragma once

#include "PluginTypes.h"

#include <QString>
#include <QStringList>

namespace airo {

// O que o Airo sabe de um plugin instalado antes de iniciar o processo dele. Quem instala
// (pacote .airoplugin) converte o manifesto nisto; o processo só pode registrar o que está aqui.
struct ExternalPluginSpec
{
    plugin::Manifest manifest;
    QStringList declaredActions;    // ids de Action que o plugin pode registrar
    QStringList declaredInputTypes; // typeIds de InputType que o plugin pode registrar
    QString executable;             // caminho absoluto do executável da plataforma atual
    QString workingDirectory;       // pasta da versão instalada
};

} // namespace airo
