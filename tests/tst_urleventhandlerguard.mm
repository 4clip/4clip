#include "UrlEventHandlerGuard.h"

#include <QTest>

#include <CoreServices/CoreServices.h>
#import <Foundation/Foundation.h>

using namespace fourclip;

// Faz o papel do QCocoaApplicationDelegate, que recebe os links fourclip://.
@interface FourclipTestUrlHandler : NSObject
- (void)handleUrlEvent:(NSAppleEventDescriptor *)event withReplyEvent:(NSAppleEventDescriptor *)reply;
@end

@implementation FourclipTestUrlHandler
- (void)handleUrlEvent:(NSAppleEventDescriptor *)event withReplyEvent:(NSAppleEventDescriptor *)reply
{
    (void)event;
    (void)reply;
}
@end

namespace {

constexpr AEEventClass UrlCode = UrlEventHandlerGuard::UrlEventCode;

bool urlHandlerInstalled()
{
    AEEventHandlerUPP handler = nullptr;
    SRefCon refcon = nullptr;
    return AEGetEventHandler(UrlCode, UrlCode, &handler, &refcon, false) == noErr;
}

// O que o Qt faz ao abrir (applicationWillFinishLaunching).
void installLikeQt(FourclipTestUrlHandler *handler)
{
    [[NSAppleEventManager sharedAppleEventManager] setEventHandler:handler
                                                       andSelector:@selector(handleUrlEvent:withReplyEvent:)
                                                     forEventClass:UrlCode
                                                        andEventID:UrlCode];
}

// O que o Qt faz no ~QGuiApplication. No macOS 26, se o tratador sumiu, lança a exceção que derruba o app.
bool removeLikeQt()
{
    @try {
        [[NSAppleEventManager sharedAppleEventManager] removeEventHandlerForEventClass:UrlCode andEventID:UrlCode];
        return true;
    } @catch (NSException *) {
        return false;
    }
}

// O que o CEF faz quando falha ao iniciar: tira o tratador do Apple Event Manager por baixo do
// NSAppleEventManager, que continua com o do Qt no mapa dele.
void removeLikeFailedCef()
{
    AEEventHandlerUPP handler = nullptr;
    SRefCon refcon = nullptr;
    QCOMPARE(AEGetEventHandler(UrlCode, UrlCode, &handler, &refcon, false), noErr);
    QCOMPARE(AERemoveEventHandler(UrlCode, UrlCode, handler, false), noErr);
}

} // namespace

class TestUrlEventHandlerGuard : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { QVERIFY(!urlHandlerInstalled()); }

    // O CEF tirou o tratador: o guarda o devolve e a remoção do Qt deixa de falhar.
    void restoresHandlerTheFailedCefRemoved()
    {
        FourclipTestUrlHandler *qt = [[FourclipTestUrlHandler alloc] init];
        installLikeQt(qt);
        removeLikeFailedCef();
        QVERIFY(!urlHandlerInstalled());

        { const UrlEventHandlerGuard guard; }

        QVERIFY(urlHandlerInstalled());
        QVERIFY(removeLikeQt());
        QVERIFY(!urlHandlerInstalled());
        [qt release];
    }

    // Com o tratador do Qt no lugar, o guarda não mexe nele.
    void keepsExistingHandler()
    {
        FourclipTestUrlHandler *qt = [[FourclipTestUrlHandler alloc] init];
        installLikeQt(qt);

        QVERIFY(!UrlEventHandlerGuard::restore());

        QVERIFY(removeLikeQt());
        QVERIFY(!urlHandlerInstalled());
        [qt release];
    }
};

QTEST_APPLESS_MAIN(TestUrlEventHandlerGuard)
#include "tst_urleventhandlerguard.moc"
