#pragma once

#include <QString>

#include <atomic>
#include <chrono>
#include <memory>
#include <vector>

namespace fourclip {

// Porta para converter uma apresentação (.pptx, .ppt, .key, .odp) em PDF com um programa
// instalado no computador (Keynote, PowerPoint, LibreOffice). Cada slide vira uma página
// parada: animações e transições do arquivo não passam para o PDF.
//
// convert() bloqueia até o programa terminar e roda fora da thread da interface
// (SlideConversionRunner). Para sozinho no tempo-limite ou quando `canceled` vira true.
class SlideConverter
{
public:
    struct Job
    {
        QString source; // apresentação original
        QString pdf; // onde gravar o PDF (a pasta já existe)
        std::chrono::milliseconds timeout {0};
        const std::atomic_bool *canceled = nullptr;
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
    virtual Result convert(const Job &job) const = 0;
};

using SlideConverters = std::vector<std::unique_ptr<SlideConverter>>;

// Os conversores deste sistema, na ordem de tentativa:
//   macOS: Keynote, PowerPoint, LibreOffice; Windows: PowerPoint, LibreOffice; Linux: LibreOffice.
SlideConverters makeSystemSlideConverters();

} // namespace fourclip
