#pragma once

namespace fourclip {

// Protege a saída do 4clip no macOS. O Qt instala o tratador de Apple Event dos links
// (kInternetEventClass/kAEGetURL) e o remove no ~QGuiApplication. Quando o Chromium Embedded
// Framework (obs-browser) falha ao iniciar (perfil em uso por outro 4clip, "CEF failed to
// initialize"), ele tira esse tratador do Apple Event Manager, mas o NSAppleEventManager continua
// com o do Qt no mapa dele; a remoção do Qt então falha e o macOS 26 aborta o app
// ("osErr==noErr", relatório "4clip encerrou inesperadamente").
//
// Declarado logo depois do QGuiApplication, é destruído logo antes dele e, se o tratador sumiu,
// devolve ao Apple Event Manager o tratador do NSAppleEventManager. Fora do macOS não faz nada.
class UrlEventHandlerGuard
{
public:
    // kInternetEventClass e kAEGetURL (Carbon): os dois valem 'GURL'.
    static constexpr unsigned int UrlEventCode = ('G' << 24) | ('U' << 16) | ('R' << 8) | 'L';

    UrlEventHandlerGuard() = default;
    ~UrlEventHandlerGuard() { restore(); }

    UrlEventHandlerGuard(const UrlEventHandlerGuard &) = delete;
    UrlEventHandlerGuard &operator=(const UrlEventHandlerGuard &) = delete;

    // true se o tratador de links tinha sumido e voltou.
    static bool restore();
};

} // namespace fourclip
