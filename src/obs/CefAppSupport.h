#pragma once

namespace fourclip {

// O Chromium Embedded Framework (obs-browser) exige que o NSApp responda a
// isHandlingSendEvent / setHandlingSendEvent: (protocolos CrAppProtocol, CrAppControlProtocol
// e CefAppProtocol). O OBS faz isso com a própria subclasse de NSApplication; no 4clip o NSApp é
// do Qt, então os métodos e os protocolos entram na classe dele em tempo de execução, sem tocar
// no Qt. Precisa rodar depois de criado o QGuiApplication e antes da primeira fonte de navegador.
class CefAppSupport
{
public:
    // Idempotente; nada faz fora do macOS.
    static void install();
};

} // namespace fourclip
