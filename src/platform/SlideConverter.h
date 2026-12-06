#pragma once

#include <QSize>
#include <QString>

#include <atomic>
#include <chrono>
#include <functional>
#include <memory>
#include <vector>

namespace fourclip {

// Porta para converter uma apresentação (.pptx, .ppt, .key, .odp) com um programa instalado no
// computador (Keynote, PowerPoint, LibreOffice). Cada slide vira uma imagem parada: animações e
// transições do arquivo não passam.
//
// O programa grava um PDF (Output::Pdf; o 4clip tira as imagens das páginas depois) ou já as
// imagens dos slides (Output::Images), o caminho mais curto quando o programa sabe fazer isso:
// sem PDF em qualidade de impressão e sem desenhar as páginas de novo.
//
// convert() bloqueia até o programa terminar e roda fora da thread da interface
// (SlideConversionRunner). Para sozinho quando o programa passa `timeout` sem dar sinal de vida
// (sem terminar nem avisar progresso) ou quando `canceled` vira true.
class SlideConverter
{
public:
    enum class Output { Pdf, Images };

    struct Job
    {
        QString source; // apresentação original
        QString pdf; // Output::Pdf: onde gravar o PDF (a pasta já existe)
        QString pagesFolder; // Output::Images: pasta vazia (já existe) das page-001.png, page-002.png…
        QSize pageSize; // Output::Images: cada slide cabe neste tamanho, sem distorcer
        std::chrono::milliseconds timeout {0};
        const std::atomic_bool *canceled = nullptr;
        // A cada slide gravado (pode ser vazio). Chamado na thread da conversão.
        std::function<void(int done, int total)> progress;
    };

    struct Result
    {
        bool converted = false;
        QString error; // motivo curto para o operador quando converted == false
    };

    virtual ~SlideConverter() = default;

    // Nome do programa, como o operador o conhece ("Keynote", "LibreOffice").
    virtual QString name() const = 0;
    // Instalado neste computador e capaz de abrir o tipo do arquivo.
    virtual bool canOpen(const QString &source) const = 0;
    virtual Output output() const { return Output::Pdf; }
    virtual Result convert(const Job &job) const = 0;
};

using SlideConverters = std::vector<std::unique_ptr<SlideConverter>>;

// Os conversores deste sistema, na ordem de tentativa:
//   macOS: Keynote, PowerPoint, LibreOffice; Windows: PowerPoint (imagens, depois PDF), LibreOffice;
//   Linux: LibreOffice.
SlideConverters makeSystemSlideConverters();

} // namespace fourclip
