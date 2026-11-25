#include "OnboardingController.h"

#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace fourclip;

// Boas-vindas: quando aparecem ao abrir o 4clip e o que este computador lembra delas.
class TestOnboardingController : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> dir;
    std::unique_ptr<QSettings> settings;

    std::unique_ptr<OnboardingController> make() { return std::make_unique<OnboardingController>(settings.get()); }

private slots:
    void init()
    {
        dir = std::make_unique<QTemporaryDir>();
        settings = std::make_unique<QSettings>(dir->filePath(QStringLiteral("settings.ini")), QSettings::IniFormat);
    }

    void cleanup()
    {
        settings.reset();
        dir.reset();
    }

    void firstOpeningShowsTheWelcome()
    {
        const auto onboarding = make();
        QVERIFY(onboarding->showOnStartup());
        QVERIFY(!onboarding->welcomeSeen());
        QVERIFY(!onboarding->tourCompleted());
        QVERIFY(onboarding->welcomeAtStartup());
    }

    void uncheckingTheBoxHidesItNextTime()
    {
        {
            const auto onboarding = make();
            onboarding->markWelcomeSeen();
            QVERIFY(onboarding->welcomeAtStartup()); // a caixa continua marcada
            onboarding->setShowOnStartup(false);
            QVERIFY(!onboarding->welcomeAtStartup());
        }
        const auto reopened = make();
        QVERIFY(reopened->welcomeSeen());
        QVERIFY(!reopened->showOnStartup());
        QVERIFY(!reopened->welcomeAtStartup());
    }

    void uncheckedButNeverSeenStillShowsOnce()
    {
        const auto onboarding = make();
        onboarding->setShowOnStartup(false);
        QVERIFY(onboarding->welcomeAtStartup());
    }

    void signalsOnlyWhenTheValueChanges()
    {
        const auto onboarding = make();
        QSignalSpy show(onboarding.get(), &OnboardingController::showOnStartupChanged);
        QSignalSpy seen(onboarding.get(), &OnboardingController::welcomeSeenChanged);
        QSignalSpy tour(onboarding.get(), &OnboardingController::tourCompletedChanged);
        onboarding->setShowOnStartup(true);
        onboarding->setShowOnStartup(false);
        onboarding->setShowOnStartup(false);
        onboarding->markWelcomeSeen();
        onboarding->markWelcomeSeen();
        onboarding->markTourCompleted();
        onboarding->markTourCompleted();
        QCOMPARE(show.count(), 1);
        QCOMPARE(seen.count(), 1);
        QCOMPARE(tour.count(), 1);
        QVERIFY(make()->tourCompleted());
    }

    void showWelcomeAsksTheMainWindow()
    {
        const auto onboarding = make();
        QSignalSpy requested(onboarding.get(), &OnboardingController::welcomeRequested);
        onboarding->showWelcome();
        QCOMPARE(requested.count(), 1);
    }
};

QTEST_GUILESS_MAIN(TestOnboardingController)
#include "tst_onboardingcontroller.moc"
