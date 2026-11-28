#pragma once

#include "SlideConverter.h"

namespace fourclip {

// Conversão pelo LibreOffice sem janela (soffice --headless --convert-to pdf). Usa um perfil
// próprio e temporário: assim funciona mesmo com o LibreOffice aberto pelo operador.
// Procura o soffice no PATH e nos lugares de instalação padrão de cada sistema.
class LibreOfficeSlideConverter final : public SlideConverter
{
public:
    QString name() const override { return QStringLiteral("LibreOffice"); }
    bool canOpen(const QString &source) const override;
    Result convert(const Job &job) const override;

private:
    static QString program();
};

} // namespace fourclip
