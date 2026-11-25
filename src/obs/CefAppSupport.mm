#include "CefAppSupport.h"

#include "Logging.h"

#import <AppKit/AppKit.h>
#include <objc/runtime.h>

#include <string>

// Mesmos nomes e assinaturas dos protocolos do Chromium (base/message_loop e include/cef_application_mac.h).
// O runtime do Objective-C junta protocolos de mesmo nome: os do CEF, quando ele carrega, são estes.
@protocol CrAppProtocol
- (BOOL)isHandlingSendEvent;
@end

@protocol CrAppControlProtocol <CrAppProtocol>
- (void)setHandlingSendEvent:(BOOL)handlingSendEvent;
@end

@protocol CefAppProtocol <CrAppControlProtocol>
@end

namespace fourclip {

namespace {

const char HandlingSendEventKey = 0;
// Tipos do Objective-C: BOOL é "B" no arm64 e "c" no x86_64.
const std::string BoolGetterTypes = std::string(@encode(BOOL)) + "@:";
const std::string BoolSetterTypes = std::string("v@:") + @encode(BOOL);

BOOL isHandlingSendEvent(id self, SEL)
{
    NSNumber *value = objc_getAssociatedObject(self, &HandlingSendEventKey);
    return value.boolValue;
}

void setHandlingSendEvent(id self, SEL, BOOL handling)
{
    objc_setAssociatedObject(self, &HandlingSendEventKey, @(handling), OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}

} // namespace

void CefAppSupport::install()
{
    NSApplication *app = [NSApplication sharedApplication];
    Class appClass = [app class];
    if ([app conformsToProtocol:@protocol(CefAppProtocol)])
        return;

    class_addMethod(appClass, @selector(isHandlingSendEvent), reinterpret_cast<IMP>(isHandlingSendEvent), BoolGetterTypes.c_str());
    class_addMethod(appClass, @selector(setHandlingSendEvent:), reinterpret_cast<IMP>(setHandlingSendEvent), BoolSetterTypes.c_str());
    class_addProtocol(appClass, @protocol(CrAppProtocol));
    class_addProtocol(appClass, @protocol(CrAppControlProtocol));
    class_addProtocol(appClass, @protocol(CefAppProtocol));
    qCDebug(lcEngine) << "NSApp preparado para o CEF:" << class_getName(appClass);
}

} // namespace fourclip
