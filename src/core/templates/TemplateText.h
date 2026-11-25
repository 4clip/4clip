#pragma once

#include <QCoreApplication>

namespace fourclip {

// Textos dos modelos de preset. Q_DECLARE_TR_FUNCTIONS fixa o contexto "ProjectTemplates" para
// todos os arquivos de src/core/templates: o lupdate grava o mesmo contexto que o tr() procura, e
// as traduções que já existiam continuam valendo depois de o registro ser dividido em arquivos.
struct TemplateText
{
    Q_DECLARE_TR_FUNCTIONS(ProjectTemplates)
};

} // namespace fourclip
