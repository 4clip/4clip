#include "AppPreferencesController.h"
#include "ExternalOutputController.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "MediaFolder.h"
#include "MemorySecretStore.h"
#include "OnAirWatch.h"
#include "OutputController.h"
#include "RecordingController.h"
#include "ScreenList.h"
#include "SleepInhibitor.h"
#include "StubColorScheme.h"
#include "StreamingController.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#ifdef Q_OS_MACOS
#include "MacSleepInhibitor.h"

#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/pwr_mgt/IOPMLib.h>
#include <unistd.h>
#endif

#include <memory>

using namespace fourclip;
using fourclip::test::FakeEngine;

namespace {

// Registra os pedidos em vez de falar com o sistema.
class FakeSleepInhibitor final : public SleepInhibitor
{
public:
    bool inhibit(const QString &reason) override
    {
        reasons.append(reason);
        m_active = true;
        return true;
    }
    void release() override
    {
        ++releases;
        m_active = false;
    }
    bool active() const override { return m_active; }
    void forget()
    {
        reasons.clear();
        releases = 0;
        m_active = false;
    }

    QStringList reasons;
    int releases = 0;

private:
    bool m_active = false;
};

class OneScreen final : public ScreenList
{
public:
    QList<ScreenInfo> screens() const override
    {
        return {{QStringLiteral("Built-in"), QStringLiteral("Tela do MacBook"), 3024, 1964, 120, true}};
    }
};

#ifdef Q_OS_MACOS
// Asserções de energia deste processo com o nome dado (lidas do próprio IOKit, sem pmset).
int ownAssertionsNamed(const QString &name)
{
    CFDictionaryRef byProcess = nullptr;
    if (IOPMCopyAssertionsByProcess(&byProcess) != kIOReturnSuccess || !byProcess)
        return -1;
    int count = 0;
    const CFIndex size = CFDictionaryGetCount(byProcess);
    QList<const void *> keys(size);
    QList<const void *> values(size);
    CFDictionaryGetKeysAndValues(byProcess, keys.data(), values.data());
    for (CFIndex i = 0; i < size; ++i) {
        int pid = 0;
        CFNumberGetValue(static_cast<CFNumberRef>(keys[i]), kCFNumberIntType, &pid);
        if (pid != getpid())
            continue;
        const auto list = static_cast<CFArrayRef>(values[i]);
        for (CFIndex j = 0; j < CFArrayGetCount(list); ++j) {
            const auto assertion = static_cast<CFDictionaryRef>(CFArrayGetValueAtIndex(list, j));
            const auto value = static_cast<CFStringRef>(CFDictionaryGetValue(assertion, kIOPMAssertionNameKey));
            if (value && QString::fromCFString(value) == name)
                ++count;
        }
    }
    CFRelease(byProcess);
    return count;
}
#endif

} // namespace

// Configurações › Geral: pasta de mídia, confirmar antes de fechar e impedir o repouso.
class TestAppPreferences : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> dir;
    std::unique_ptr<QSettings> settings;
    FakeEngine *engine = nullptr;
    MemorySecretStore secrets;
    StreamingController *streaming = nullptr;
    RecordingController *recording = nullptr;
    OutputController *output = nullptr;
    OneScreen screens;
    InputModel *inputs = nullptr;
    ExternalOutputController *externals = nullptr;
    OnAirWatch *onAir = nullptr;
    FakeSleepInhibitor sleep;
    fourclip::test::StubColorScheme colorScheme;
    std::unique_ptr<AppPreferencesController> prefs;

    QString fallbackFolder() const { return dir->filePath(QStringLiteral("Filmes")); }

    void makePreferences()
    {
        prefs = std::make_unique<AppPreferencesController>(
            AppPreferencesController::Services{settings.get(), &sleep, onAir, fallbackFolder(), &colorScheme});
    }

private slots:
    void init()
    {
        dir = std::make_unique<QTemporaryDir>();
        QDir(dir->path()).mkpath(QStringLiteral("Filmes"));
        settings = std::make_unique<QSettings>(dir->filePath(QStringLiteral("settings.ini")), QSettings::IniFormat);
        engine = new FakeEngine(this);
        streaming = new StreamingController(&secrets, keepChosenMix, this);
        recording = new RecordingController([] { return QStringLiteral("Evento"); }, {}, keepChosenMix, this);
        recording->update({{QStringLiteral("folder"), dir->path()}});
        output = new OutputController(engine, streaming, recording, this);
        inputs = new InputModel(this);
        externals = new ExternalOutputController(engine, &screens, inputs, QStringLiteral("ESTUDIO"), this);
        onAir = new OnAirWatch(output, externals, this);
        sleep.forget();
        makePreferences();
    }

    // O tema é do computador, como o resto da página: lido do mesmo QSettings ao abrir.
    void themeComesFromTheSameSettings()
    {
        QVERIFY(prefs->theme());
        QCOMPARE(prefs->theme()->mode(), ThemePreference::Dark);
        prefs->theme()->setMode(ThemePreference::Light);
        makePreferences();
        QCOMPARE(prefs->theme()->mode(), ThemePreference::Light);
        QVERIFY(prefs->theme()->light());
    }

    void cleanup()
    {
        prefs.reset();
        delete onAir;
        delete externals;
        delete inputs;
        delete output;
        delete recording;
        delete streaming;
        delete engine;
        settings.reset();
        dir.reset();
    }

    // --- Padrões e persistência ---

    void defaultsAreConfirmCloseSleepAndSystemFolder()
    {
        QVERIFY(prefs->confirmClose());
        QVERIFY(prefs->preventSleep());
        QCOMPARE(prefs->mediaFolder(), fallbackFolder());
        QVERIFY(!prefs->mediaFolderMissing());
        QVERIFY(prefs->freeSpaceGb() >= 0);
    }

    void choicesSurviveARestart()
    {
        const QString chosen = dir->filePath(QStringLiteral("Mídia"));
        QDir().mkpath(chosen);
        prefs->chooseMediaFolder(QUrl::fromLocalFile(chosen));
        prefs->setConfirmClose(false);
        prefs->setPreventSleep(false);

        makePreferences();
        QCOMPARE(prefs->mediaFolder(), chosen);
        QVERIFY(!prefs->confirmClose());
        QVERIFY(!prefs->preventSleep());
    }

    void notifiesOnlyWhenTheValueChanges()
    {
        QSignalSpy confirm(prefs.get(), &AppPreferencesController::confirmCloseChanged);
        QSignalSpy folder(prefs.get(), &AppPreferencesController::mediaFolderChanged);
        prefs->setConfirmClose(true);
        prefs->refreshMediaFolder();
        QCOMPARE(confirm.count(), 0);
        QCOMPARE(folder.count(), 0);
        prefs->setConfirmClose(false);
        QCOMPARE(confirm.count(), 1);
    }

    // --- Pasta de mídia ---

    void folderThatDoesNotExistIsIgnored()
    {
        QSignalSpy folder(prefs.get(), &AppPreferencesController::mediaFolderChanged);
        prefs->chooseMediaFolder(QUrl::fromLocalFile(dir->filePath(QStringLiteral("não existe"))));
        QCOMPARE(prefs->mediaFolder(), fallbackFolder());
        QCOMPARE(folder.count(), 0);
    }

    // Disco externo desconectado: os seletores abrem na pasta do sistema e a página avisa.
    void vanishedFolderFallsBackToTheSystemOne()
    {
        const QString chosen = dir->filePath(QStringLiteral("Externo"));
        QDir().mkpath(chosen);
        prefs->chooseMediaFolder(QUrl::fromLocalFile(chosen));
        QCOMPARE(prefs->mediaFolder(), chosen);

        QSignalSpy folder(prefs.get(), &AppPreferencesController::mediaFolderChanged);
        QDir(chosen).removeRecursively();
        prefs->refreshMediaFolder();
        QCOMPARE(folder.count(), 1);
        QVERIFY(prefs->mediaFolderMissing());
        QCOMPARE(prefs->mediaFolder(), fallbackFolder());

        QDir().mkpath(chosen); // o disco voltou
        prefs->refreshMediaFolder();
        QVERIFY(!prefs->mediaFolderMissing());
        QCOMPARE(prefs->mediaFolder(), chosen);
    }

    void vanishedFolderAtStartupFallsBack()
    {
        settings->setValue(QStringLiteral("preferences/mediaFolder"), dir->filePath(QStringLiteral("sumiu")));
        makePreferences();
        QVERIFY(prefs->mediaFolderMissing());
        QCOMPARE(prefs->mediaFolder(), fallbackFolder());
    }

    void labelShortensTheHomeFolder()
    {
        MediaFolder folder(QDir::homePath() + QStringLiteral("/Movies"));
        QCOMPARE(folder.label(), QStringLiteral("~/Movies"));
        // A pasta temporária fica fora da pasta do usuário no macOS e dentro dela no Windows
        // (AppData\Local\Temp): o rótulo encurta só no segundo caso.
        MediaFolder temporary(dir->path());
        const QString path = QDir::cleanPath(dir->path());
        const QString home = QDir::cleanPath(QDir::homePath()) + QLatin1Char('/');
        QCOMPARE(temporary.label(), path.startsWith(home) ? QStringLiteral("~/") + path.mid(home.size()) : path);
    }

    // Campo vazio: pasta de mídia; com arquivo, a pasta dele (se ainda existe).
    void fileDialogsStartInTheMediaFolderWhenEmpty()
    {
        QCOMPARE(prefs->startFolderFor({}), QUrl::fromLocalFile(fallbackFolder()));
        const QString file = dir->filePath(QStringLiteral("Filmes/abertura.mp4"));
        QCOMPARE(prefs->startFolderFor(file), QUrl::fromLocalFile(fallbackFolder()));
        QCOMPARE(prefs->startFolderFor(QStringLiteral("/pasta/que/sumiu/video.mp4")),
                 QUrl::fromLocalFile(fallbackFolder()));
    }

    // Disco externo que sai com o 4clip aberto: o seletor já abre na do sistema, sem esperar a
    // página Geral abrir de novo (refreshMediaFolder).
    void fileDialogsNoticeAVanishedFolderRightAway()
    {
        const QString chosen = dir->filePath(QStringLiteral("Externo"));
        QDir().mkpath(chosen);
        prefs->chooseMediaFolder(QUrl::fromLocalFile(chosen));
        QCOMPARE(prefs->startFolderFor({}), QUrl::fromLocalFile(chosen));

        QDir(chosen).removeRecursively();
        QCOMPARE(prefs->startFolderFor({}), QUrl::fromLocalFile(fallbackFolder()));
        QDir().mkpath(chosen); // voltou
        QCOMPARE(prefs->startFolderFor({}), QUrl::fromLocalFile(chosen));
    }

    // Pasta que perdeu a permissão (chmod, volume de rede de outra conta): não dá para listar.
    void unreadableFolderFallsBackWithItsOwnWarning()
    {
        const QString chosen = dir->filePath(QStringLiteral("Trancada"));
        QDir().mkpath(chosen);
        prefs->chooseMediaFolder(QUrl::fromLocalFile(chosen));
        QFile::setPermissions(chosen, QFileDevice::Permissions());
        if (QFileInfo(chosen).isReadable()) {
            QFile::setPermissions(chosen, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
            QSKIP("Rodando com permissão de ler tudo (root)");
        }
        prefs->refreshMediaFolder();
        QVERIFY(prefs->mediaFolderMissing());
        QVERIFY(prefs->mediaFolderUnreadable());
        QCOMPARE(prefs->mediaFolder(), fallbackFolder());
        QCOMPARE(prefs->startFolderFor({}), QUrl::fromLocalFile(fallbackFolder()));

        QFile::setPermissions(chosen, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
        prefs->refreshMediaFolder();
        QVERIFY(!prefs->mediaFolderMissing());
        QVERIFY(!prefs->mediaFolderUnreadable());
        QCOMPARE(prefs->mediaFolder(), chosen);
    }

    void unreadableFolderCannotBeChosen()
    {
        const QString chosen = dir->filePath(QStringLiteral("Trancada"));
        QDir().mkpath(chosen);
        QFile::setPermissions(chosen, QFileDevice::Permissions());
        const bool readable = QFileInfo(chosen).isReadable();
        if (!readable)
            prefs->chooseMediaFolder(QUrl::fromLocalFile(chosen));
        QFile::setPermissions(chosen, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
        if (readable)
            QSKIP("Rodando com permissão de ler tudo (root)");
        QCOMPARE(prefs->mediaFolder(), fallbackFolder());
        QVERIFY(!prefs->mediaFolderMissing());
    }

    // --- Impedir repouso ---

    void sleepIsPreventedWhileTheFourclipIsOpen()
    {
        QVERIFY(sleep.active());
        QCOMPARE(sleep.reasons, QStringList{QStringLiteral("4clip aberto: evita o repouso")});
    }

    void turningSleepOffAndOnIsLive()
    {
        prefs->setPreventSleep(false);
        QVERIFY(!sleep.active());
        QCOMPARE(sleep.releases, 1);
        prefs->setPreventSleep(true);
        QVERIFY(sleep.active());
        QCOMPARE(sleep.reasons.size(), 2);
    }

    void sleepOffAtStartupNeverInhibits()
    {
        prefs.reset();
        sleep.forget();
        settings->setValue(QStringLiteral("preferences/preventSleep"), false);
        makePreferences();
        QVERIFY(!sleep.active());
        QVERIFY(sleep.reasons.isEmpty());
    }

    // --- Confirmar antes de fechar ---

    void closesDirectlyWithNothingOnAir()
    {
        QVERIFY(!prefs->closeNeedsConfirmation());
    }

    void asksWhileRecording()
    {
        output->toggleRecording();
        QVERIFY(prefs->closeNeedsConfirmation());
    }

    // O estado real vem do motor (a transmissão confirmada), não do clique.
    void asksWhileStreaming()
    {
        emit engine->streamingStateChanged(true);
        QVERIFY(output->streaming());
        QVERIFY(prefs->closeNeedsConfirmation());
        emit engine->streamingStateChanged(false);
        QVERIFY(!prefs->closeNeedsConfirmation());
    }

    void asksWithAnExternalOutputOn()
    {
        externals->setActive(2, true);
        QVERIFY(prefs->closeNeedsConfirmation());
        externals->setActive(2, false);
        QVERIFY(!prefs->closeNeedsConfirmation());
    }

    void asksWithTheScreenOutputOn()
    {
        output->setFullscreenOutput(true);
        QVERIFY(prefs->closeNeedsConfirmation());
    }

    void optionOffClosesDirectly()
    {
        output->toggleRecording();
        prefs->setConfirmClose(false);
        QVERIFY(!prefs->closeNeedsConfirmation());
    }

    // Depois do "Fechar o 4clip" do diálogo, o fechamento seguinte passa direto.
    void confirmedCloseIsNotAskedAgain()
    {
        output->toggleRecording();
        prefs->allowClose();
        QVERIFY(!prefs->closeNeedsConfirmation());
    }

    // A pergunta aberta precisa saber que a gravação parou (atalho, API, disco cheio).
    void confirmationFollowsWhatIsOnAir()
    {
        QSignalSpy needs(prefs.get(), &AppPreferencesController::closeNeedsConfirmationChanged);
        output->toggleRecording();
        QCOMPARE(needs.count(), 1);
        QVERIFY(prefs->property("closeNeedsConfirmation").toBool());
        output->toggleRecording();
        QCOMPARE(needs.count(), 2);
        QVERIFY(!prefs->property("closeNeedsConfirmation").toBool());
    }

    void confirmationFollowsTheOptionAndTheAnswer()
    {
        output->toggleRecording();
        QSignalSpy needs(prefs.get(), &AppPreferencesController::closeNeedsConfirmationChanged);
        prefs->setConfirmClose(false);
        QCOMPARE(needs.count(), 1);
        prefs->setConfirmClose(true);
        QCOMPARE(needs.count(), 2);
        prefs->allowClose();
        QCOMPARE(needs.count(), 3);
        QVERIFY(!prefs->closeNeedsConfirmation());
        prefs->allowClose(); // de novo: nada muda
        QCOMPARE(needs.count(), 3);
    }

#ifdef Q_OS_MACOS
    // A asserção de verdade, só deste processo: criada, vista no IOKit e solta.
    void macAssertionIsCreatedAndReleased()
    {
        const QString reason = QStringLiteral("4clip ao vivo (teste)");
        {
            MacSleepInhibitor inhibitor;
            QVERIFY(inhibitor.inhibit(reason));
            QVERIFY(inhibitor.active());
            QVERIFY(inhibitor.inhibit(reason)); // de novo: a mesma, não uma segunda
            QCOMPARE(ownAssertionsNamed(reason), 1);
            inhibitor.release();
            QVERIFY(!inhibitor.active());
            QCOMPARE(ownAssertionsNamed(reason), 0);
            QVERIFY(inhibitor.inhibit(reason));
        } // destruir solta
        QCOMPARE(ownAssertionsNamed(reason), 0);
    }
#endif
};

QTEST_GUILESS_MAIN(TestAppPreferences)
#include "tst_apppreferences.moc"
