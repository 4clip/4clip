#include "NdiLibraryPaths.h"
#include "NdiRuntime.h"
#include "fakendi/FakeNdiControl.h"

#include <QFileInfo>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeNdiControl;

namespace {

// Caminhos dos runtimes falsos, vindos do CMake: o completo e um "antigo", sem
// NDIlib_send_send_audio_v3.
const QString FakeNdi = QStringLiteral(FOURCLIP_FAKE_NDI);
const QString FakeNdiOld = QStringLiteral(FOURCLIP_FAKE_NDI_OLD);
const QString NowhereNdi = QStringLiteral("/nao/existe/libndi.dylib");

QProcessEnvironment environment(const QString &v6, const QString &v5)
{
    QProcessEnvironment env;
    env.insert(QStringLiteral("NDI_RUNTIME_DIR_V6"), v6);
    env.insert(QStringLiteral("NDI_RUNTIME_DIR_V5"), v5);
    return env;
}

bool samePath(const QString &a, const QString &b)
{
    return QFileInfo(a).canonicalFilePath() == QFileInfo(b).canonicalFilePath();
}

} // namespace

class TestNdiRuntime : public QObject
{
    Q_OBJECT

private:
    FakeNdiControl fake{FakeNdi};

private slots:
    void init()
    {
        QVERIFY(fake.loaded());
        fake.reset();
    }

    void candidatesFollowTheOfficialOrder()
    {
#ifndef Q_OS_MACOS
        QSKIP("A ordem fixa do desenho é a do macOS.");
#else
        const QStringList paths = NdiLibraryPaths::standard(environment(QStringLiteral("/v6"), QStringLiteral("/v5")));
        const QStringList expected{
            QStringLiteral("/v6/libndi.dylib"),
            QStringLiteral("/v5/libndi.dylib"),
            QStringLiteral("/usr/local/lib/libndi.dylib"),
            QStringLiteral("/Library/NDI SDK for Apple/lib/macOS/libndi.dylib"),
            QStringLiteral("/Applications/NDI Scan Converter.app/Contents/Frameworks/libndi.dylib"),
        };
        QCOMPARE(paths, expected);
#endif
    }

    void emptyVariablesAreIgnored()
    {
        const QStringList paths = NdiLibraryPaths::standard(environment(QString(), QStringLiteral("  ")));
        QCOMPARE(paths, NdiLibraryPaths::standard(QProcessEnvironment()));
        for (const QString &path : paths)
            QVERIFY2(!path.startsWith(QLatin1Char('/') + QStringLiteral("libndi")), qPrintable(path));
    }

    void neverTheAdvancedLibrary()
    {
        for (const QString &path : NdiLibraryPaths::standard(environment(QStringLiteral("/v6"), QStringLiteral("/v5"))))
            QVERIFY2(!path.contains(QStringLiteral("advanced")), qPrintable(path));
    }

    void noLibraryAnywhereIsMissing()
    {
        const NdiRuntime runtime(QStringList{NowhereNdi});
        QCOMPARE(runtime.state(), RuntimeState::Missing);
        QVERIFY(!runtime.api());
        QVERIFY(runtime.libraryPath().isEmpty());
    }

    void emptyListIsMissing()
    {
        QCOMPARE(NdiRuntime(QStringList{}).state(), RuntimeState::Missing);
    }

    void completeRuntimeIsReadyAndInitializedOnce()
    {
        {
            const NdiRuntime runtime(QStringList{FakeNdi});
            QCOMPARE(runtime.state(), RuntimeState::Ready);
            QVERIFY(runtime.api());
            QVERIFY(runtime.api()->sendAudio);
            QVERIFY(samePath(runtime.libraryPath(), FakeNdi));
            QVERIFY(runtime.version().contains(QStringLiteral("Fake NDI")));
            QCOMPARE(fake.initializeCalls(), 1);
            QCOMPARE(fake.destroyCalls(), 0);
        }
        QCOMPARE(fake.destroyCalls(), 1);
    }

    void runtimeWithoutARequiredFunctionIsIncomplete()
    {
        const NdiRuntime runtime(QStringList{FakeNdiOld});
        QCOMPARE(runtime.state(), RuntimeState::Incomplete);
        QVERIFY(!runtime.api());
    }

    void nextGoodCandidateWinsAfterAnIncompleteOne()
    {
        const NdiRuntime runtime(QStringList{NowhereNdi, FakeNdiOld, FakeNdi});
        QCOMPARE(runtime.state(), RuntimeState::Ready);
        QVERIFY(samePath(runtime.libraryPath(), FakeNdi));
        QCOMPARE(fake.initializeCalls(), 1);
    }

    void incompleteWinsOverMissingWhenNothingServes()
    {
        QCOMPARE(NdiRuntime(QStringList{FakeNdiOld, NowhereNdi}).state(), RuntimeState::Incomplete);
    }

    void unsupportedCpuIsIncompleteAndNeverInitializes()
    {
        fake.setCpuSupported(false);
        {
            const NdiRuntime runtime(QStringList{FakeNdi});
            QCOMPARE(runtime.state(), RuntimeState::Incomplete);
            QVERIFY(!runtime.api());
        }
        QCOMPARE(fake.initializeCalls(), 0);
        QCOMPARE(fake.destroyCalls(), 0);
    }
};

QTEST_GUILESS_MAIN(TestNdiRuntime)
#include "tst_ndiruntime.moc"
