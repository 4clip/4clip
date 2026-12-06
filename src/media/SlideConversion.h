#pragma once

#include "SlideConverter.h"

#include <QSize>
#include <QString>
#include <QStringList>

#include <functional>

namespace fourclip {

// Uma conversão de apresentação, tentando os conversores em ordem até um dar certo. No fim, as
// imagens dos slides ficam prontas no cache, fora da thread da interface:
//   - conversor que grava PDF: o PDF vai num arquivo provisório ao lado do destino e só é
//     renomeado no fim (um PDF pela metade nunca parece pronto); depois as páginas viram
//     imagens no tamanho do quadro aqui mesmo, para recriar a fonte no motor não travar a tela;
//   - conversor que grava as imagens (PowerPoint do Windows): elas vão para `pagesFolder`, que só
//     vale com o marcador gravado no fim (SlidePageFolder).
struct SlideConversion
{
    enum class Outcome { Converted, NoConverter, Failed, Canceled };

    // As imagens gravadas pelo programa não são refeitas quando o quadro muda (a fonte as
    // ajusta): saem pelo menos em Full HD, para um quadro maior depois não ficar borrado.
    static constexpr QSize MinimumImageSize {1920, 1080};

    struct Result
    {
        Outcome outcome = Outcome::Failed;
        QStringList errors; // "Keynote: motivo", um por programa que tentou
    };

    // Avisos de dentro da conversão, chamados na thread dela (podem ser vazios).
    struct Listener
    {
        std::function<void(const QString &program)> attempting; // antes de tentar cada programa
        std::function<void(int done, int total)> progress; // slides gravados ou páginas prontas
    };

    QString source;
    QString pdf; // onde fica o PDF, se o conversor grava PDF
    QString pagesFolder; // onde ficam as imagens, se o conversor grava imagens
    QSize pageSize; // tamanho do quadro do programa
    std::chrono::milliseconds timeout {0};

    Result run(const SlideConverters &converters, const std::atomic_bool &canceled, const Listener &listener) const;

private:
    SlideConverter::Job jobFor(const std::atomic_bool &canceled, const Listener &listener) const;
    SlideConverter::Result toPdf(const SlideConverter &converter, SlideConverter::Job job) const;
    SlideConverter::Result toImages(const SlideConverter &converter, SlideConverter::Job job) const;
    bool publishPdf(const QString &partial) const;
    void prerender(const SlideConverter::Job &job) const;
};

} // namespace fourclip
