#include "StubColorScheme.h"
#include "ThemePreference.h"

#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace fourclip;
using fourclip::test::StubColorScheme;

// Configurações › Geral › Tema: escolha, persistência por computador e "Do sistema".
class TestThemePreference : public QObject
{
    Q_OBJECT

    std::unique_ptr<QTemporaryDir> dir;
    std::unique_ptr<QSettings> settings;
    StubColorScheme system;

    QString settingsPath() const { return dir->filePath(QStringLiteral("fourclip.ini")); }
    std::unique_ptr<QSettings> openSettings() const
    {
        return std::make_unique<QSettings>(settingsPath(), QSettings::IniFormat);
    }
    std::unique_ptr<ThemePreference> makeTheme()
    {
        return std::make_unique<ThemePreference>(settings.get(), &system);
    }

private slots:
    void init()
    {
        dir = std::make_unique<QTemporaryDir>();
        settings = openSettings();
        system.setLight(false);
        system.native.reset();
        system.nativeCalls = 0;
    }

    void startsDarkWhenNothingWasChosen()
    {
        system.setLight(true);
        const auto theme = makeTheme();
        QCOMPARE(theme->mode(), ThemePreference::Dark);
        QVERIFY(!theme->light());
    }

    void choosingLightSwitchesAndSaves()
    {
        const auto theme = makeTheme();
        QSignalSpy mode(theme.get(), &ThemePreference::modeChanged);
        QSignalSpy light(theme.get(), &ThemePreference::lightChanged);
        theme->setMode(ThemePreference::Light);
        QCOMPARE(mode.count(), 1);
        QCOMPARE(light.count(), 1);
        QVERIFY(theme->light());
        QCOMPARE(settings->value(QStringLiteral("preferences/theme")).toString(), QStringLiteral("light"));
    }

    void choosingTheSameModeEmitsNothing()
    {
        const auto theme = makeTheme();
        QSignalSpy mode(theme.get(), &ThemePreference::modeChanged);
        QSignalSpy light(theme.get(), &ThemePreference::lightChanged);
        theme->setMode(ThemePreference::Dark);
        QCOMPARE(mode.count(), 0);
        QCOMPARE(light.count(), 0);
    }

    void choiceSurvivesRestart()
    {
        makeTheme()->setMode(ThemePreference::Light);
        settings->sync();
        settings = openSettings();
        const auto theme = makeTheme();
        QCOMPARE(theme->mode(), ThemePreference::Light);
        QVERIFY(theme->light());
    }

    void unknownSavedValueFallsBackToDark()
    {
        settings->setValue(QStringLiteral("preferences/theme"), QStringLiteral("roxo"));
        const auto theme = makeTheme();
        QCOMPARE(theme->mode(), ThemePreference::Dark);
        QVERIFY(!theme->light());
    }

    void invalidModeFromQmlIsIgnored()
    {
        const auto theme = makeTheme();
        QSignalSpy mode(theme.get(), &ThemePreference::modeChanged);
        theme->setMode(static_cast<ThemePreference::Mode>(7));
        QCOMPARE(mode.count(), 0);
        QCOMPARE(theme->mode(), ThemePreference::Dark);
    }

    void systemModeFollowsTheSystemLive()
    {
        const auto theme = makeTheme();
        theme->setMode(ThemePreference::System);
        QVERIFY(!theme->light());
        QSignalSpy light(theme.get(), &ThemePreference::lightChanged);
        system.setLight(true);
        QCOMPARE(light.count(), 1);
        QVERIFY(theme->light());
        system.setLight(false);
        QCOMPARE(light.count(), 2);
        QVERIFY(!theme->light());
    }

    void systemModeStartsWithTheSystemScheme()
    {
        settings->setValue(QStringLiteral("preferences/theme"), QStringLiteral("system"));
        system.setLight(true);
        const auto theme = makeTheme();
        QCOMPARE(theme->mode(), ThemePreference::System);
        QVERIFY(theme->light());
    }

    void fixedModesIgnoreTheSystem()
    {
        const auto theme = makeTheme();
        theme->setMode(ThemePreference::Light);
        QSignalSpy light(theme.get(), &ThemePreference::lightChanged);
        system.setLight(true);
        system.setLight(false);
        QCOMPARE(light.count(), 0);
        QVERIFY(theme->light());
    }

    void nativeUiFollowsTheChoice()
    {
        const auto theme = makeTheme();
        QCOMPARE(system.native, std::optional<bool>(false)); // escuro ao abrir
        theme->setMode(ThemePreference::Light);
        QCOMPARE(system.native, std::optional<bool>(true));
        theme->setMode(ThemePreference::System);
        QVERIFY(!system.native.has_value()); // volta a seguir o sistema
    }

    void leavingSystemModeKeepsTheChosenPalette()
    {
        const auto theme = makeTheme();
        theme->setMode(ThemePreference::System);
        system.setLight(true);
        QSignalSpy light(theme.get(), &ThemePreference::lightChanged);
        theme->setMode(ThemePreference::Light);
        QCOMPARE(light.count(), 0); // já estava claro
        theme->setMode(ThemePreference::Dark);
        QCOMPARE(light.count(), 1);
        QVERIFY(!theme->light());
    }
};

QTEST_GUILESS_MAIN(TestThemePreference)
#include "tst_themepreference.moc"
