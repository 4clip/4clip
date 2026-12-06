#include "SlideConverter.h"

#include "AppleScriptSlideConverter.h"
#include "LibreOfficeSlideConverter.h"
#include "WindowsPowerPointSlideConverter.h"

#include <QtGlobal>

namespace fourclip {

SlideConverters makeSystemSlideConverters()
{
    SlideConverters converters;
#if defined(Q_OS_MACOS)
    converters.push_back(AppleScriptSlideConverter::keynote());
    converters.push_back(AppleScriptSlideConverter::powerPoint());
#elif defined(Q_OS_WIN)
    converters.push_back(WindowsPowerPointSlideConverter::images());
    converters.push_back(WindowsPowerPointSlideConverter::pdf()); // reserva: o caminho antigo, por PDF
#endif
    converters.push_back(std::make_unique<LibreOfficeSlideConverter>());
    return converters;
}

} // namespace fourclip
