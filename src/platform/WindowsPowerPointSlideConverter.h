#pragma once

#include "SlideConverter.h"

namespace fourclip {

// Conversão pelo PowerPoint do Windows, por automação COM num script do PowerShell: abre a
// apresentação só para leitura e sem janela, exporta e fecha. Fecha o PowerPoint só se não
// havia outra apresentação aberta pelo operador, mesmo quando a exportação falha.
//
// Duas exportações, tentadas nesta ordem na cadeia (makeSystemSlideConverters):
//   - images(): cada slide visível (os ocultos ficam de fora, como na apresentação de slides)
//     vira PNG no tamanho pedido, avisando o andamento slide a slide ("progress 3 40", ver
//     ConversionProcess). Sem PDF no meio: o PDF em qualidade de impressão e o desenho das
//     páginas depois eram a maior parte da espera;
//   - pdf(): o PDF (ppSaveAsPDF), o caminho antigo, de reserva se a exportação de imagens falhar.
class WindowsPowerPointSlideConverter final : public SlideConverter
{
public:
    // O que o script grava e os comandos que exportam (com a apresentação aberta em $doc).
    struct Export
    {
        Output output = Output::Images;
        QString commands;
    };

    explicit WindowsPowerPointSlideConverter(Export exportWith);

    static std::unique_ptr<SlideConverter> images();
    static std::unique_ptr<SlideConverter> pdf();

    QString name() const override { return QStringLiteral("PowerPoint"); }
    bool canOpen(const QString &source) const override;
    Output output() const override { return m_export.output; }
    Result convert(const Job &job) const override;

private:
    Export m_export;
};

} // namespace fourclip
