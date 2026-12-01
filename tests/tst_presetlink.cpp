#include "DemoProject.h"
#include "OpenLink.h"
#include "PresetLinkController.h"
#include "PresetsController.h"

#include <QFile>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace fourclip;

using Outcome = PresetLinkController::Outcome;

// Links fourclip://open?preset=<nome>: o que o link abre, e o que ele não pode fazer.
class TestPresetLink : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> dir;
    std::unique_ptr<QSettings> settings;
    std::unique_ptr<PresetsController> presets;
    std::unique_ptr<PresetLinkController> link;
    Project current;
    bool onAir = false;

    QString path(const QString &file) const { return dir->filePath(file + QStringLiteral(".4clip")); }

    QString savePreset(const QString &file, const QString &name)
    {
        return presets->saveAs(path(file), name, {}) ? path(file) : QString();
    }

    static QUrl url(const char *text) { return QUrl(QString::fromUtf8(text)); }

private slots:
    void init()
    {
        dir = std::make_unique<QTemporaryDir>();
        settings = std::make_unique<QSettings>(dir->filePath(QStringLiteral("settings.ini")), QSettings::IniFormat);
        current = makeDemoProject();
        onAir = false;
        PresetsController::Hooks hooks{[this] { return current; }, [this](const Project &project) { current = project; },
                                       [this](const QString &name, const QString &) { current.name = name; },
                                       {}};
        presets = std::make_unique<PresetsController>(PresetHistory(settings.get()), hooks);
        link = std::make_unique<PresetLinkController>(
            PresetLinkController::Parts{presets.get(), [this] { return onAir; }});
    }

    void cleanup()
    {
        link.reset();
        presets.reset();
        settings.reset();
        dir.reset();
    }

    // A URL do seletor de arquivos vira caminho do sistema: espaços e acentos decodificados e, no
    // Windows, sem a barra antes da letra do disco ("/C:/..." não existe).
    void localPathFromTheFileDialog()
    {
        QCOMPARE(presets->localPath(url("file:///Users/ana/V%C3%ADdeo%201.mp4")),
                 QStringLiteral("/Users/ana/Vídeo 1.mp4"));
#ifdef Q_OS_WIN
        // Só no Windows o Qt tira a barra antes da letra do disco; o CI do Windows confere.
        QCOMPARE(presets->localPath(url("file:///C:/Users/Jo%C3%A3o/culto.mp4")), QStringLiteral("C:/Users/João/culto.mp4"));
#endif
    }

    void parsesThePresetName_data()
    {
        QTest::addColumn<QUrl>("address");
        QTest::addColumn<bool>("recognized");
        QTest::addColumn<QString>("preset");
        const QString sunday = QStringLiteral("Culto de domingo");
        QTest::newRow("espaço como %20") << url("fourclip://open?preset=Culto%20de%20domingo") << true << sunday;
        QTest::newRow("espaço como +") << url("fourclip://open?preset=Culto+de+domingo") << true << sunday;
        QTest::newRow("mais de verdade") << url("fourclip://open?preset=A%2BB") << true << QStringLiteral("A+B");
        QTest::newRow("acentos") << url("fourclip://open?preset=Ora%C3%A7%C3%A3o") << true << QStringLiteral("Oração");
        QTest::newRow("maiúsculas no esquema") << url("FOURCLIP://OPEN?preset=x") << true << QStringLiteral("x");
        QTest::newRow("espaços em volta") << url("fourclip://open?preset=%20x%20") << true << QStringLiteral("x");
        QTest::newRow("sem parâmetro") << url("fourclip://open") << true << QString();
        QTest::newRow("parâmetro vazio") << url("fourclip://open?preset=") << true << QString();
        QTest::newRow("outro parâmetro") << url("fourclip://open?file=/etc/passwd") << true << QString();
        QTest::newRow("quebra de linha") << url("fourclip://open?preset=a%0Ab") << true << QString();
        QTest::newRow("caractere nulo") << url("fourclip://open?preset=a%00b") << true << QString();
        QTest::newRow("UTF-8 inválido") << url("fourclip://open?preset=%FF%FE") << true << QString();
        QTest::newRow("nome longo demais")
            << QUrl(QStringLiteral("fourclip://open?preset=") + QString(OpenLink::MaxPresetNameLength + 1, QLatin1Char('a')))
            << true << QString();
        QTest::newRow("URL longa demais")
            << QUrl(QStringLiteral("fourclip://open?preset=x&lixo=") + QString(OpenLink::MaxUrlLength, QLatin1Char('a')))
            << false << QString();
        QTest::newRow("só trazer para frente") << url("fourclip://show") << true << QString();
        QTest::newRow("show não abre preset") << url("fourclip://show?preset=x") << true << QString();
        QTest::newRow("outro comando") << url("fourclip://plugin/meuhinario") << false << QString();
        QTest::newRow("outro esquema") << url("https://open?preset=x") << false << QString();
        QTest::newRow("arquivo") << url("file:///tmp/a.4clip") << false << QString();
        QTest::newRow("vazia") << QUrl() << false << QString();
    }

    void parsesThePresetName()
    {
        QFETCH(QUrl, address);
        QFETCH(bool, recognized);
        QFETCH(QString, preset);
        const OpenLink parsed = OpenLink::parse(address);
        QCOMPARE(parsed.recognized, recognized);
        QCOMPARE(parsed.preset, preset);
    }

    void opensTheKnownPresetByName()
    {
        const QString sunday = savePreset(QStringLiteral("domingo"), QStringLiteral("Culto de domingo"));
        const QString youth = savePreset(QStringLiteral("jovens"), QStringLiteral("Culto de jovens"));
        QVERIFY(!sunday.isEmpty() && !youth.isEmpty());
        QCOMPARE(presets->currentPath(), youth);
        QSignalSpy activated(link.get(), &PresetLinkController::activationRequested);
        QSignalSpy opened(link.get(), &PresetLinkController::presetOpened);
        QSignalSpy presetsScreen(link.get(), &PresetLinkController::presetsRequested);

        // Sem diferenciar maiúsculas.
        QCOMPARE(link->open(url("fourclip://open?preset=culto%20de%20DOMINGO")), Outcome::Opened);

        QCOMPARE(presets->currentPath(), sunday);
        QCOMPARE(current.name, QStringLiteral("Culto de domingo"));
        QCOMPARE(activated.count(), 1);
        QCOMPARE(opened.count(), 1);
        QCOMPARE(opened.first().first().toString(), sunday);
        QCOMPARE(presetsScreen.count(), 0);
    }

    void presetAlreadyOpenOnlyComesForward()
    {
        savePreset(QStringLiteral("domingo"), QStringLiteral("Culto de domingo"));
        current.name = QStringLiteral("Culto de domingo (com mudanças não salvas)");
        QSignalSpy activated(link.get(), &PresetLinkController::activationRequested);
        QSignalSpy reopened(presets.get(), &PresetsController::opened);

        QCOMPARE(link->open(url("fourclip://open?preset=Culto%20de%20domingo")), Outcome::AlreadyOpen);

        // Não recarrega do disco: o que o operador mudou fica.
        QCOMPARE(reopened.count(), 0);
        QCOMPARE(current.name, QStringLiteral("Culto de domingo (com mudanças não salvas)"));
        QCOMPARE(activated.count(), 1);
    }

    void unknownEmptyOrMalformedNameShowsThePresets_data()
    {
        QTest::addColumn<QUrl>("address");
        QTest::newRow("nome desconhecido") << url("fourclip://open?preset=Casamento");
        QTest::newRow("sem parâmetro") << url("fourclip://open");
        QTest::newRow("vazio") << url("fourclip://open?preset=");
        QTest::newRow("só espaços") << url("fourclip://open?preset=%20%20");
        QTest::newRow("malformado") << url("fourclip://open?preset=Culto%0Ade%20domingo");
        QTest::newRow("caminho no lugar do nome") << url("fourclip://open?preset=..%2F..%2Fdomingo.4clip");
    }

    void unknownEmptyOrMalformedNameShowsThePresets()
    {
        QFETCH(QUrl, address);
        savePreset(QStringLiteral("domingo"), QStringLiteral("Culto de domingo"));
        const QString open = savePreset(QStringLiteral("jovens"), QStringLiteral("Culto de jovens"));
        QSignalSpy activated(link.get(), &PresetLinkController::activationRequested);
        QSignalSpy presetsScreen(link.get(), &PresetLinkController::presetsRequested);

        QCOMPARE(link->open(address), Outcome::ShowPresets);

        QCOMPARE(presets->currentPath(), open);
        QCOMPARE(activated.count(), 1);
        QCOMPARE(presetsScreen.count(), 1);
    }

    // Volta do Meu Hinário depois de autorizar: a janela vem para frente e nada mais muda, nem
    // com algo no ar (o preset aberto e a tela atual ficam).
    void showOnlyBringsTheWindowForward()
    {
        savePreset(QStringLiteral("domingo"), QStringLiteral("Culto de domingo"));
        const QString open = savePreset(QStringLiteral("jovens"), QStringLiteral("Culto de jovens"));
        onAir = true;
        QSignalSpy activated(link.get(), &PresetLinkController::activationRequested);
        QSignalSpy presetsScreen(link.get(), &PresetLinkController::presetsRequested);
        QSignalSpy refused(link.get(), &PresetLinkController::refused);

        QCOMPARE(link->open(url("fourclip://show")), Outcome::Shown);
        QCOMPARE(link->open(url("fourclip://show?preset=Culto%20de%20domingo")), Outcome::Shown);

        QCOMPARE(presets->currentPath(), open);
        QCOMPARE(activated.count(), 2);
        QCOMPARE(presetsScreen.count(), 0);
        QCOMPARE(refused.count(), 0);
    }

    void otherLinksAreIgnored()
    {
        savePreset(QStringLiteral("domingo"), QStringLiteral("Culto de domingo"));
        QSignalSpy activated(link.get(), &PresetLinkController::activationRequested);
        QSignalSpy presetsScreen(link.get(), &PresetLinkController::presetsRequested);

        QCOMPARE(link->open(url("fourclip://plugin/meuhinario")), Outcome::Ignored);
        QCOMPARE(link->open(QUrl::fromLocalFile(path(QStringLiteral("domingo")))), Outcome::Ignored);

        QCOMPARE(activated.count(), 0);
        QCOMPARE(presetsScreen.count(), 0);
    }

    void onAirKeepsTheOpenPreset()
    {
        savePreset(QStringLiteral("domingo"), QStringLiteral("Culto de domingo"));
        const QString open = savePreset(QStringLiteral("jovens"), QStringLiteral("Culto de jovens"));
        onAir = true;
        QSignalSpy activated(link.get(), &PresetLinkController::activationRequested);
        QSignalSpy refused(link.get(), &PresetLinkController::refused);

        QCOMPARE(link->open(url("fourclip://open?preset=Culto%20de%20domingo")), Outcome::KeptOnAir);

        QCOMPARE(presets->currentPath(), open);
        QCOMPARE(activated.count(), 1);
        QCOMPARE(refused.count(), 1);
        QVERIFY(refused.first().first().toString().contains(QStringLiteral("Culto de domingo")));
        // O que já está aberto continua sendo só trazer a janela.
        QCOMPARE(link->open(url("fourclip://open?preset=Culto%20de%20jovens")), Outcome::AlreadyOpen);
    }

    void presetFileThatNoLongerOpensShowsThePresets()
    {
        const QString sunday = savePreset(QStringLiteral("domingo"), QStringLiteral("Culto de domingo"));
        const QString open = savePreset(QStringLiteral("jovens"), QStringLiteral("Culto de jovens"));
        QCOMPARE(link->pathForName(QStringLiteral("Culto de domingo")), sunday);
        QVERIFY(QFile::remove(sunday));
        QSignalSpy presetsScreen(link.get(), &PresetLinkController::presetsRequested);

        QCOMPARE(link->open(url("fourclip://open?preset=Culto%20de%20domingo")), Outcome::ShowPresets);

        QCOMPARE(presets->currentPath(), open);
        QCOMPARE(presetsScreen.count(), 1);
    }
};

QTEST_GUILESS_MAIN(TestPresetLink)
#include "tst_presetlink.moc"
