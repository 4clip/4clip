#pragma once

#include "SlideConverter.h"

namespace fourclip {

// Conversão pelo PowerPoint do Windows, por automação COM num script do PowerShell: abre a
// apresentação só para leitura e sem janela, salva como PDF (ppSaveAsPDF) e fecha. Fecha o
// PowerPoint só se não havia outra apresentação aberta pelo operador.
class WindowsPowerPointSlideConverter final : public SlideConverter
{
public:
    QString name() const override { return QStringLiteral("PowerPoint"); }
    bool canOpen(const QString &source) const override;
    Result convert(const Job &job) const override;
};

} // namespace fourclip
