#pragma once

#include <QProcessEnvironment>
#include <QStringList>

namespace fourclip {

// Onde procurar o runtime do NDI, na ordem em que o primeiro bom vence (NdiRuntime). Função
// pura do ambiente e da plataforma: só obedece às variáveis oficiais da NDI
// (NDI_RUNTIME_DIR_V6/V5); os testes passam o ambiente que quiserem.
//
// macOS: $NDI_RUNTIME_DIR_V6, $NDI_RUNTIME_DIR_V5, /usr/local/lib (NDI Runtime), o SDK em
// /Library/NDI SDK for Apple e, por último, a libndi.dylib comum do "NDI Scan Converter.app"
// (NDI Tools 6). Nunca a libndi_advanced.dylib dos outros apps do NDI Tools (outra licença).
class NdiLibraryPaths
{
public:
    static QStringList standard(const QProcessEnvironment &environment = QProcessEnvironment::systemEnvironment());

private:
    static QStringList fromVariables(const QProcessEnvironment &environment);
    static QStringList fixedPlaces();
};

} // namespace fourclip
