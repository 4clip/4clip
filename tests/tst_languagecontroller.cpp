#include "LanguageController.h"

#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;

class TestLanguageController : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir translations; // sem nenhum .qm: só o idioma de origem
    QTemporaryDir config;

    std::unique_ptr<QSettings> settings() const
    {
        return std::make_unique<QSettings>(config.filePath(QStringLiteral("fourclip.ini")), QSettings::IniFormat);
    }

private slots:
    void sourceLanguageIsAlwaysAvailable()
    {
        auto store = settings();
        LanguageController language(translations.path(), store.get());

        QCOMPARE(language.installedCodes(), QStringList{QStringLiteral("pt_BR")});
        const QVariantList options = language.available();
        QCOMPARE(options.size(), 2); // "igual ao sistema" + português
        QVERIFY(options.at(0).toMap().value(QStringLiteral("code")).toString().isEmpty());
        QCOMPARE(options.at(1).toMap().value(QStringLiteral("code")).toString(), QStringLiteral("pt_BR"));
    }

    void unknownLanguageIsRefused()
    {
        auto store = settings();
        LanguageController language(translations.path(), store.get());
        language.applySaved();
        QSignalSpy changed(&language, &LanguageController::changed);

        QVERIFY(!language.setLanguage(QStringLiteral("xx_XX")));
        QCOMPARE(changed.count(), 0);
        QCOMPARE(language.effective(), QStringLiteral("pt_BR"));
    }

    void choiceIsSavedAndRestored()
    {
        {
            auto store = settings();
            LanguageController language(translations.path(), store.get());
            QVERIFY(language.setLanguage(QStringLiteral("pt_BR")));
            QCOMPARE(language.current(), QStringLiteral("pt_BR"));
        }
        auto store = settings();
        LanguageController reopened(translations.path(), store.get());
        reopened.applySaved();
        QCOMPARE(reopened.current(), QStringLiteral("pt_BR"));
        QCOMPARE(reopened.effective(), QStringLiteral("pt_BR"));
    }

    void savedLanguageThatNoLongerExistsFallsBackToSystem()
    {
        auto store = settings();
        store->setValue(QStringLiteral("interface/language"), QStringLiteral("de_DE"));
        LanguageController language(translations.path(), store.get());
        language.applySaved();

        QVERIFY(language.current().isEmpty());
        // Sem tradução para o idioma do sistema, fica o de origem.
        QCOMPARE(language.effective(), QStringLiteral("pt_BR"));
    }

    void translationWithContentIsOfferedAndAppliedLive()
    {
        auto store = settings();
        LanguageController language(QStringLiteral(":/test-i18n"), store.get());
        QVERIFY(language.installedCodes().contains(QStringLiteral("en")));

        QVERIFY(language.setLanguage(QStringLiteral("en")));

        QCOMPARE(language.effective(), QStringLiteral("en"));
        QCOMPARE(QCoreApplication::translate("fourclip::LanguageController", "Igual ao sistema: %1"),
                 QStringLiteral("Same as system: %1"));
        const QString systemOption = language.available().at(0).toMap().value(QStringLiteral("name")).toString();
        QVERIFY2(systemOption.startsWith(QStringLiteral("Same as system")), qPrintable(systemOption));

        // Voltar ao português remove a tradução.
        QVERIFY(language.setLanguage(QStringLiteral("pt_BR")));
        QCOMPARE(QCoreApplication::translate("fourclip::LanguageController", "Igual ao sistema: %1"),
                 QStringLiteral("Igual ao sistema: %1"));
    }

    // No macOS o Qt pede "Preferences..." (QMenuBar, depois MAC_APPLICATION_MENU) para o item de Ajustes do menu
    // "4clip"; o 4clip responde com o seu texto, à frente da tradução do qtbase, em qualquer idioma.
    void macPreferencesItemIsCalledAjustes()
    {
        auto store = settings();
        LanguageController language(QStringLiteral(":/test-i18n"), store.get());
        const auto preferences = [](const char *context) { return QCoreApplication::translate(context, "Preferences..."); };

        QVERIFY(language.setLanguage(QStringLiteral("pt_BR")));
        QCOMPARE(preferences("QMenuBar"), QStringLiteral("Ajustes…"));
        QCOMPARE(preferences("MAC_APPLICATION_MENU"), QStringLiteral("Ajustes…"));
        QVERIFY(language.setLanguage(QStringLiteral("en")));
        QCOMPARE(preferences("QMenuBar"), QStringLiteral("Ajustes…")); // a tradução de teste não tem a frase
        QCOMPARE(QCoreApplication::translate("MAC_APPLICATION_MENU", "Quit %1"), QStringLiteral("Quit %1"));
    }

    void systemChoiceEmitsChange()
    {
        auto store = settings();
        LanguageController language(translations.path(), store.get());
        QSignalSpy changed(&language, &LanguageController::changed);
        QVERIFY(language.setLanguage({}));
        QCOMPARE(changed.count(), 1);
        QVERIFY(store->value(QStringLiteral("interface/language")).toString().isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestLanguageController)
#include "tst_languagecontroller.moc"
