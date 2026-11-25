#include "BrowserUrl.h"
#include "InputCatalog.h"
#include "InputDraft.h"
#include "LanguageController.h"
#include "LayerRules.h"
#include "MediaCopier.h"
#include "MediaPackPlan.h"
#include "NdiInputAvailability.h"
#include "NdiSource.h"
#include "PresetFiles.h"
#include "ProjectSerializer.h"
#include "ProjectTemplates.h"
#include "S3Config.h"
#include "SlideDeck.h"
#include "StreamDestination.h"
#include "StreamUrl.h"

#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QRegularExpression>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>
#include <QXmlStreamReader>

#include <algorithm>

using namespace fourclip;

// Textos traduzidos por funções fora de classe (namespace fourclip::X): o contexto que o lupdate
// grava no i18n/fourclip_en.ts precisa ser o mesmo que o tr() procura ao rodar. Carrega o fourclip_en
// de verdade (compilado do .ts do app) e confere uma mensagem de cada arquivo em inglês.
class TestTranslationContexts : public QObject
{
    Q_OBJECT

private:
    // Tradução preenchida mas não revisada (no singular; plural vazio não conta).
    static bool isSuggestion(QXmlStreamReader &xml)
    {
        const bool unfinished = xml.attributes().value(QLatin1String("type")) == u"unfinished";
        return !xml.readElementText(QXmlStreamReader::IncludeChildElements).trimmed().isEmpty() && unfinished;
    }

    QTemporaryDir folder;
    std::unique_ptr<QSettings> settings;
    std::unique_ptr<LanguageController> language;

private slots:
    void initTestCase()
    {
        QVERIFY(folder.isValid());
        settings = std::make_unique<QSettings>(folder.filePath(QStringLiteral("fourclip.ini")), QSettings::IniFormat);
        language = std::make_unique<LanguageController>(QStringLiteral(":/app-i18n"), settings.get());
        QVERIFY(language->setLanguage(QStringLiteral("en")));
    }

    void browserUrl() { QCOMPARE(BrowserUrl::problem({}), QStringLiteral("Type the page address.")); }

    void ndiInputAvailability()
    {
        QCOMPARE(NdiInputAvailability::problem(RuntimeState::Missing),
                 QStringLiteral("NDI needs NDI Tools installed on this computer. Install it and open 4clip again."));
    }

    void ndiSource() { QCOMPARE(NdiSource().problem(), QStringLiteral("Choose an NDI source from the list.")); }

    void inputCatalog()
    {
        QCOMPARE(InputCatalog::info(InputKind::Camera).category, QStringLiteral("Cameras and capture"));
    }

    void inputDraft()
    {
        Input camera;
        camera.kind = InputKind::Camera;
        QCOMPARE(InputDraft::validateSource(camera), QStringLiteral("Choose a camera."));
    }

    void layerRules()
    {
        Input input;
        input.id = 1;
        input.layers.append(InputLayer{1, {}});
        QCOMPARE(LayerRules::validate(input, {input}), QStringLiteral("An input cannot be a layer of itself."));
    }

    void streamDestination()
    {
        const StreamDestination destination;
        QCOMPARE(destination.problem(false), QStringLiteral("The stream key is missing."));
    }

    void streamUrl()
    {
        QCOMPARE(StreamUrl::problem(StreamSource{}, {}),
                 QStringLiteral("Paste the stream address (srt://, rtmp://, https://…m3u8)."));
    }

    void projectTemplates() { QCOMPARE(ProjectTemplates::create({}).name, QStringLiteral("New preset")); }

    // Os modelos por evento ficam em src/core/templates e precisam do mesmo contexto.
    void eventTemplatesTranslate()
    {
        const Project church = ProjectTemplates::create(QStringLiteral("church"));
        QCOMPARE(church.name, QStringLiteral("Church service"));
        const auto lyrics = std::find_if(church.inputs.cbegin(), church.inputs.cend(),
                                         [](const Input &input) { return input.id == 9; });
        QVERIFY(lyrics != church.inputs.cend());
        QCOMPARE(lyrics->name, QStringLiteral("Lyrics"));
    }

    void projectSerializer()
    {
        Project project;
        QString error;
        QVERIFY(!ProjectSerializer::fromJson(QByteArrayLiteral("[]"), &project, &error));
        QCOMPARE(error, QStringLiteral("This file is not an 4clip preset."));
    }

    void s3Config()
    {
        const S3Config config;
        QCOMPARE(config.problem().text(), QStringLiteral("Enter the bucket."));
    }

    // A pasta no balde é caminho, não texto de tela: em inglês continua "Sem preset", senão
    // trocar o idioma dividiria as gravações em duas pastas.
    void s3FolderIgnoresLanguage()
    {
        const S3Config config;
        const QString key = config.objectKey(QStringLiteral("a.mp4"), {}, QDateTime::currentDateTime());
        QVERIFY2(key.startsWith(QStringLiteral("Sem preset/")), qPrintable(key));
    }

    void presetFiles()
    {
        Project project;
        QString error;
        QVERIFY(!PresetFiles::load(folder.filePath(QStringLiteral("sumiu.4clip")), &project, &error));
        QVERIFY2(error.startsWith(QStringLiteral("Could not open sumiu.4clip")), qPrintable(error));
    }

    void mediaCopier()
    {
        // Uma pasta dentro de um arquivo comum não pode ser criada.
        const QString blocker = folder.filePath(QStringLiteral("arquivo"));
        QFile file(blocker);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.close();
        MediaPackPlan plan;
        plan.folder = blocker + QStringLiteral("/mídias");
        QString error;
        QCOMPARE(MediaCopier::copy(plan, {}, &error), MediaCopier::Result::Failed);
        QCOMPARE(error, QStringLiteral("Could not create the folder %1.").arg(plan.folder));
    }

    void slideDeck()
    {
        QString error;
        QVERIFY(SlideDeck::renderPages(folder.filePath(QStringLiteral("sumiu.pdf")), QSize(64, 36), &error).isEmpty());
        QCOMPARE(error, QStringLiteral("Could not open the PDF: sumiu.pdf"));
    }

    // O lupdate sugere sozinho (type="unfinished") o inglês de textos iguais em outras telas.
    // Sugestão não revisada não vai ao ar: sem o -nounfinished do lrelease, a tela ficaria metade
    // em inglês. Confere todas as sugestões do .ts.
    void unfinishedSuggestionsStayOut()
    {
        QFile ts(QStringLiteral(FOURCLIP_SOURCE_DIR "/i18n/fourclip_en.ts"));
        QVERIFY(ts.open(QIODevice::ReadOnly));
        QXmlStreamReader xml(&ts);
        QString context;
        QString source;
        QList<std::pair<QString, QString>> suggestions;
        while (!xml.atEnd()) {
            if (xml.readNext() != QXmlStreamReader::StartElement)
                continue;
            if (xml.name() == u"name")
                context = xml.readElementText();
            else if (xml.name() == u"source")
                source = xml.readElementText();
            else if (xml.name() == u"translation" && isSuggestion(xml))
                suggestions.append({context, source});
        }
        QVERIFY2(!xml.hasError(), qPrintable(xml.errorString()));
        if (suggestions.isEmpty())
            QSKIP("O .ts não tem sugestão do lupdate agora.");
        for (const auto &[suggestedContext, suggestedSource] : std::as_const(suggestions)) {
            const QByteArray contextUtf8 = suggestedContext.toUtf8();
            const QByteArray sourceUtf8 = suggestedSource.toUtf8();
            QCOMPARE(QCoreApplication::translate(contextUtf8.constData(), sourceUtf8.constData()), suggestedSource);
        }
    }

    // Guarda contra o defeito voltar em arquivo novo: um tr() livre faz o lupdate gravar o
    // contexto pelo escopo (fourclip::X) e o programa procurar outro (X). Texto variável no
    // translate() só com QT_TRANSLATE_NOOP no mesmo arquivo, que fixa o contexto nos dois lados.
    void noFreeTrHelpers()
    {
        static const QRegularExpression freeTr(QStringLiteral(R"(\bQString\s+tr\s*\(\s*const\s+char)"));
        static const QRegularExpression variableTranslate(
            QStringLiteral(R"(QCoreApplication::translate\(\s*[^,]+,\s*[A-Za-z_])"));
        // CloudMessage guarda contexto e texto já marcados com QT_TRANSLATE_NOOP por quem cria; o
        // plugin de exemplo roda em outro processo e não entra no fourclip_en.ts.
        const QStringList allowed{QStringLiteral("src/cloud/CloudMessage.cpp"),
                                  QStringLiteral("plugins/exemplo-externo/ExemploPlugin.cpp")};
        const QDir root(QStringLiteral(FOURCLIP_SOURCE_DIR));
        QStringList offenders;
        int scanned = 0;
        for (const QString &top : {QStringLiteral("src"), QStringLiteral("plugins")}) {
            QDirIterator files(root.filePath(top), {QStringLiteral("*.cpp"), QStringLiteral("*.h")}, QDir::Files,
                               QDirIterator::Subdirectories);
            while (files.hasNext()) {
                const QString path = root.relativeFilePath(files.next());
                QFile file(root.filePath(path));
                QVERIFY(file.open(QIODevice::ReadOnly));
                const QString code = QString::fromUtf8(file.readAll());
                ++scanned;
                const bool variable = variableTranslate.match(code).hasMatch()
                    && !code.contains(QLatin1String("QT_TRANSLATE_NOOP("));
                if (!allowed.contains(path) && (freeTr.match(code).hasMatch() || variable))
                    offenders.append(path);
            }
        }
        QVERIFY(scanned > 0);
        QVERIFY2(offenders.isEmpty(), qPrintable(offenders.join(QStringLiteral(", "))));
    }
};

QTEST_MAIN(TestTranslationContexts)
#include "tst_translationcontexts.moc"
