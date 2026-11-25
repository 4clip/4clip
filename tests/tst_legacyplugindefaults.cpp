#include "LegacyPluginDefaults.h"

#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace airo;

// O Placar deixou de começar ativo: quem já abria o Airo sem ter escolhido continua com ele
// ligado; instalação nova e escolha guardada não mudam.
class TestLegacyPluginDefaults : public QObject
{
    Q_OBJECT

private:
    static inline const QString PlacarActiveKey = QStringLiteral("plugins/io.airo.placar/active");
    static inline const QString WelcomeSeenKey = QStringLiteral("onboarding/welcomeSeen");

    QTemporaryDir dir;
    std::unique_ptr<QSettings> settings;

private slots:
    void init()
    {
        settings = std::make_unique<QSettings>(dir.filePath(QStringLiteral("s.ini")), QSettings::IniFormat);
        settings->clear();
    }

    void newInstallStaysWithoutAChoice()
    {
        LegacyPluginDefaults::keepPlacarActive(*settings);
        QVERIFY(!settings->contains(PlacarActiveKey));
    }

    void newInstallStaysOffAfterTheWelcome()
    {
        LegacyPluginDefaults::keepPlacarActive(*settings); // 1ª abertura
        settings->setValue(WelcomeSeenKey, true);           // fechou as boas-vindas
        LegacyPluginDefaults::keepPlacarActive(*settings); // 2ª abertura
        QVERIFY(!settings->value(PlacarActiveKey, false).toBool());
    }

    void earlierUserKeepsThePlacarActive()
    {
        settings->setValue(WelcomeSeenKey, true);
        LegacyPluginDefaults::keepPlacarActive(*settings);
        QCOMPARE(settings->value(PlacarActiveKey), QVariant(true));
    }

    void savedChoiceWins()
    {
        settings->setValue(WelcomeSeenKey, true);
        settings->setValue(PlacarActiveKey, false);
        LegacyPluginDefaults::keepPlacarActive(*settings);
        QCOMPARE(settings->value(PlacarActiveKey).toBool(), false);
    }

    void secondCallChangesNothing()
    {
        settings->setValue(WelcomeSeenKey, true);
        LegacyPluginDefaults::keepPlacarActive(*settings);
        settings->setValue(PlacarActiveKey, false); // o operador desligou depois
        LegacyPluginDefaults::keepPlacarActive(*settings);
        QCOMPARE(settings->value(PlacarActiveKey).toBool(), false);
    }
};

QTEST_GUILESS_MAIN(TestLegacyPluginDefaults)
#include "tst_legacyplugindefaults.moc"
