#include "UrlEventHandlerGuard.h"

#include "Logging.h"

#include <CoreServices/CoreServices.h>
#import <Foundation/Foundation.h>

// Alvo do evento de sonda: nunca recebe nada, só faz o NSAppleEventManager instalar o tratador dele.
@interface FourclipAppleEventProbe : NSObject
- (void)handleEvent:(NSAppleEventDescriptor *)event withReplyEvent:(NSAppleEventDescriptor *)reply;
@end

@implementation FourclipAppleEventProbe
- (void)handleEvent:(NSAppleEventDescriptor *)event withReplyEvent:(NSAppleEventDescriptor *)reply
{
    (void)event;
    (void)reply;
}
@end

namespace fourclip {

namespace {

// Código de um evento que ninguém manda ('4cpb'): só serve para ler o tratador do NSAppleEventManager.
constexpr AEEventClass ProbeCode = ('4' << 24) | ('c' << 16) | ('p' << 8) | 'b';

struct AppleEventHandler
{
    AEEventHandlerUPP proc = nullptr;
    SRefCon refcon = nullptr;
};

bool installed(AEEventClass code, AppleEventHandler *handler)
{
    return AEGetEventHandler(code, code, &handler->proc, &handler->refcon, false) == noErr;
}

// O tratador em C que o NSAppleEventManager instala para todo evento registrado nele: ele procura
// o alvo e o seletor no próprio mapa, que o Qt ainda tem para o 'GURL'.
bool readFoundationHandler(AppleEventHandler *handler)
{
    NSAppleEventManager *manager = [NSAppleEventManager sharedAppleEventManager];
    FourclipAppleEventProbe *probe = [[FourclipAppleEventProbe alloc] init];
    [manager setEventHandler:probe
                 andSelector:@selector(handleEvent:withReplyEvent:)
               forEventClass:ProbeCode
                  andEventID:ProbeCode];
    const bool found = installed(ProbeCode, handler);
    if (found)
        [manager removeEventHandlerForEventClass:ProbeCode andEventID:ProbeCode];
    [probe release];
    return found;
}

} // namespace

bool UrlEventHandlerGuard::restore()
{
    AppleEventHandler handler;
    if (installed(UrlEventCode, &handler) || !readFoundationHandler(&handler))
        return false;
    // O CEF tirou o tratador só no Apple Event Manager; o mapa do NSAppleEventManager ainda tem o
    // do Qt. O mesmo tratador em C de volta deixa a remoção do Qt achar o que remover.
    const OSErr error = AEInstallEventHandler(UrlEventCode, UrlEventCode, handler.proc, handler.refcon, false);
    qCInfo(lcApp) << "Tratador de links do macOS tinha sumido (CEF); devolvido para o Qt, resultado" << error;
    return error == noErr;
}

} // namespace fourclip
