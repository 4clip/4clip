#include "AppMenuController.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip;

class TestAppMenuController : public QObject
{
    Q_OBJECT

private:
    QList<QUrl> m_opened;

    AppMenuController::UrlOpener recorder()
    {
        return [this](const QUrl &url) {
            m_opened.append(url);
            return true;
        };
    }

    std::unique_ptr<AppMenuController> menu(const QUrl &notices = {})
    {
        return std::make_unique<AppMenuController>(
            AboutFacts{QStringLiteral("0.1.2"), QStringLiteral("1d90655"), notices, {}}, recorder());
    }

private slots:
    void init() { m_opened.clear(); }

    void showsVersionBuildAndSite()
    {
        const auto controller = menu();
        QCOMPARE(controller->version(), QStringLiteral("0.1.2"));
        QCOMPARE(controller->build(), QStringLiteral("1d90655"));
        QCOMPARE(controller->websiteUrl(), QUrl(QStringLiteral("https://4clip.io")));
        QCOMPARE(controller->websiteLabel(), QStringLiteral("4clip.io"));
    }

    void aboutAndQuitAlwaysAnswer()
    {
        const auto controller = menu();
        controller->setDialogOpen(true);
        QSignalSpy about(controller.get(), &AppMenuController::aboutRequested);
        QSignalSpy quit(controller.get(), &AppMenuController::quitRequested);
        controller->showAbout();
        controller->quit();
        QCOMPARE(about.count(), 1);
        QCOMPARE(quit.count(), 1);
    }

    // Ajustes e Atalhos não abrem por cima de outro diálogo.
    void preferencesAndShortcutsWaitForOpenDialog()
    {
        const auto controller = menu();
        QSignalSpy preferences(controller.get(), &AppMenuController::preferencesRequested);
        QSignalSpy shortcuts(controller.get(), &AppMenuController::shortcutsRequested);
        QSignalSpy availability(controller.get(), &AppMenuController::dialogOpenChanged);

        controller->setDialogOpen(true);
        QVERIFY(!controller->dialogsAvailable());
        QVERIFY(!controller->showPreferences());
        QVERIFY(!controller->showShortcuts());
        QCOMPARE(preferences.count(), 0);
        QCOMPARE(shortcuts.count(), 0);

        controller->setDialogOpen(false);
        QVERIFY(controller->dialogsAvailable());
        QVERIFY(controller->showPreferences());
        QVERIFY(controller->showShortcuts());
        QCOMPARE(preferences.count(), 1);
        QCOMPARE(shortcuts.count(), 1);
        QCOMPARE(availability.count(), 2);
    }

    void dialogOpenNotifiesOnlyOnChange()
    {
        const auto controller = menu();
        QSignalSpy availability(controller.get(), &AppMenuController::dialogOpenChanged);
        controller->setDialogOpen(false);
        QCOMPARE(availability.count(), 0);
    }

    void opensTheSite()
    {
        const auto controller = menu();
        QVERIFY(controller->openWebsite());
        QCOMPARE(m_opened, QList<QUrl>{AppMenuController::website()});
    }

    void opensNoticesWhenThePackageHasThem()
    {
        const QUrl notices = QUrl::fromLocalFile(QStringLiteral("/4clip.app/Contents/Resources/THIRD-PARTY-NOTICES.txt"));
        const auto controller = menu(notices);
        QVERIFY(controller->noticesAvailable());
        QVERIFY(controller->openThirdPartyNotices());
        QCOMPARE(m_opened, QList<QUrl>{notices});
    }

    void ignoresNoticesWithoutTheFile()
    {
        const auto controller = menu();
        QVERIFY(!controller->noticesAvailable());
        QVERIFY(!controller->openThirdPartyNotices());
        QVERIFY(m_opened.isEmpty());
    }

    void opensTheLogsFolder()
    {
        const QUrl logs = QUrl::fromLocalFile(QStringLiteral("/dados/4clip/logs"));
        const auto controller = std::make_unique<AppMenuController>(
            AboutFacts{QStringLiteral("0.1.2"), QStringLiteral("1d90655"), {}, logs}, recorder());
        QVERIFY(controller->openLogsFolder());
        QCOMPARE(m_opened, QList<QUrl>{logs});
    }

    void ignoresTheLogsFolderWhenUnknown()
    {
        const auto controller = menu();
        QVERIFY(!controller->openLogsFolder());
        QVERIFY(m_opened.isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestAppMenuController)
#include "tst_appmenucontroller.moc"
