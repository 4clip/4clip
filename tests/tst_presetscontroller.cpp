#include "DemoProject.h"
#include "MemorySecretStore.h"
#include "PresetFiles.h"
#include "PluginInput.h"
#include "PresetsController.h"
#include "StreamingController.h"
#include "TrainingMode.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace fourclip;

// Presets: salvar, abrir, recentes, abrir ao iniciar. O "App" aqui são três funções.
class TestPresetsController : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> dir;
    std::unique_ptr<QSettings> settings;
    std::unique_ptr<PresetsController> presets;
    Project current;
    QList<Project> opened;
    QStringList activePlugins; // o que o "registro de plugins" do App diria

    QString path(const QString &name) const { return dir->filePath(name + QStringLiteral(".4clip")); }

    static QByteArray contents(const QString &file)
    {
        QFile reader(file);
        return reader.open(QIODevice::ReadOnly) ? reader.readAll() : QByteArray();
    }

    static QJsonObject rootOf(const QString &file) { return QJsonDocument::fromJson(contents(file)).object(); }

    static const Input *inputOf(const Project &project, InputId id)
    {
        for (const Input &input : project.inputs) {
            if (input.id == id)
                return &input;
        }
        return nullptr;
    }

    void makeController()
    {
        PresetsController::Hooks hooks{
            [this] { return current; },
            [this](const Project &project) {
                opened.append(project);
                current = project;
            },
            [this](const QString &name, const QString &description) {
                current.name = name;
                current.description = description;
            },
            [this](const QString &pluginId) { return activePlugins.contains(pluginId); }};
        presets = std::make_unique<PresetsController>(PresetHistory(settings.get()), hooks);
    }

private slots:
    void init()
    {
        dir = std::make_unique<QTemporaryDir>();
        settings = std::make_unique<QSettings>(dir->filePath(QStringLiteral("settings.ini")), QSettings::IniFormat);
        current = makeDemoProject();
        opened.clear();
        activePlugins.clear();
        makeController();
    }

    void cleanup()
    {
        presets.reset();
        settings.reset();
        dir.reset();
    }

    void saveWithoutFileAsksForSaveAs()
    {
        QVERIFY(!presets->save());
        QVERIFY(presets->currentPath().isEmpty());
    }

    void saveAsWritesRenamesAndRemembers()
    {
        const QString file = path(QStringLiteral("domingo"));
        QVERIFY(presets->saveAs(file, QStringLiteral("  Culto de domingo  "), QStringLiteral("Manhã")));

        QCOMPARE(presets->currentPath(), file);
        QCOMPARE(current.name, QStringLiteral("Culto de domingo"));
        QCOMPARE(current.description, QStringLiteral("Manhã"));
        const auto summary = PresetFiles::summarize(file);
        QVERIFY(summary.has_value());
        QCOMPARE(summary->name, QStringLiteral("Culto de domingo"));
        QCOMPARE(summary->inputCount, int(current.inputs.size()));
        QCOMPARE(presets->recent().first().toMap().value(QStringLiteral("path")).toString(), file);
    }

    void saveAsRunsTheHookBeforeCopyingTheProject()
    {
        int calls = 0;
        presets->setBeforeSaveAs([this, &calls] {
            ++calls;
            current.inputs.removeLast(); // o que o gancho muda já vai para o arquivo novo
        });
        const QString file = path(QStringLiteral("quarta"));
        QVERIFY(presets->saveAs(file, QStringLiteral("Evento quarta"), {}));
        QCOMPARE(calls, 1);
        QCOMPARE(PresetFiles::summarize(file)->inputCount, int(current.inputs.size()));
        QVERIFY(presets->save());
        QCOMPARE(calls, 1); // salvar no mesmo arquivo não divide nada
    }

    void saveGoesToTheCurrentFile()
    {
        const QString file = path(QStringLiteral("a"));
        QVERIFY(presets->saveAs(file, QStringLiteral("A"), {}));
        current.inputs.removeLast();
        QVERIFY(presets->save());
        QCOMPARE(PresetFiles::summarize(file)->inputCount, int(current.inputs.size()));
    }

    void openLoadsTheProjectAndMovesItToTop()
    {
        QVERIFY(presets->saveAs(path(QStringLiteral("a")), QStringLiteral("A"), {}));
        QVERIFY(presets->saveAs(path(QStringLiteral("b")), QStringLiteral("B"), {}));

        QVERIFY(presets->openPreset(path(QStringLiteral("a"))));

        QCOMPARE(opened.size(), 1);
        QCOMPARE(opened.first().name, QStringLiteral("A"));
        QCOMPARE(presets->currentPath(), path(QStringLiteral("a")));
        QCOMPARE(presets->recent().first().toMap().value(QStringLiteral("name")).toString(), QStringLiteral("A"));
        QCOMPARE(presets->recent().size(), 2);
    }

    void openingABrokenFileFailsAndKeepsTheProject()
    {
        QFile broken(path(QStringLiteral("broken")));
        QVERIFY(broken.open(QIODevice::WriteOnly));
        broken.write("não é preset");
        broken.close();
        QSignalSpy failed(presets.get(), &PresetsController::failed);

        QVERIFY(!presets->openPreset(broken.fileName()));

        QCOMPARE(failed.size(), 1);
        QVERIFY(opened.isEmpty());
        QVERIFY(presets->currentPath().isEmpty());
    }

    void recentKeepsAtMostTwelve()
    {
        for (int i = 0; i < PresetHistory::MaxRecent + 3; ++i)
            QVERIFY(presets->saveAs(path(QString::number(i)), QString::number(i), {}));
        QCOMPARE(presets->recent().size(), PresetHistory::MaxRecent);
    }

    void autoOpenOpensAtStartup()
    {
        const QString file = path(QStringLiteral("fixo"));
        QVERIFY(presets->saveAs(file, QStringLiteral("Fixo"), {}));
        presets->setAutoOpen(file, true);
        QVERIFY(presets->recent().first().toMap().value(QStringLiteral("autoOpen")).toBool());

        makeController(); // como se o app abrisse de novo
        QVERIFY(presets->openAtStartup());
        QCOMPARE(opened.last().name, QStringLiteral("Fixo"));
        QCOMPARE(presets->currentPath(), file);
    }

    void startupWithoutAutoOpenDoesNothing()
    {
        QVERIFY(!presets->openAtStartup());
        QVERIFY(opened.isEmpty());
    }

    void forgettingTheAutoOpenPresetTurnsItOff()
    {
        const QString file = path(QStringLiteral("fixo"));
        QVERIFY(presets->saveAs(file, QStringLiteral("Fixo"), {}));
        presets->setAutoOpen(file, true);
        presets->forget(file);
        QVERIFY(presets->recent().isEmpty());
        QVERIFY(!presets->openAtStartup());
    }

    void newFromTemplateStartsWithoutFile()
    {
        QVERIFY(presets->saveAs(path(QStringLiteral("a")), QStringLiteral("A"), {}));
        presets->newFromTemplate(QStringLiteral("empty"));
        QVERIFY(presets->currentPath().isEmpty());
        QVERIFY(opened.last().inputs.isEmpty());
    }

    void templatesCarrySection()
    {
        const QStringList sections{QStringLiteral("start"), QStringLiteral("basic"), QStringLiteral("event"), QStringLiteral("example")};
        const QVariantList templates = presets->templates();
        QVERIFY(!templates.isEmpty());
        for (const QVariant &item : templates) {
            const QVariantMap map = item.toMap();
            QVERIFY2(sections.contains(map.value(QStringLiteral("section")).toString()),
                     qPrintable(map.value(QStringLiteral("key")).toString()));
        }
    }

    void newFromTemplateOpensEventTemplate()
    {
        QVERIFY(presets->saveAs(path(QStringLiteral("a")), QStringLiteral("A"), {}));
        presets->newFromTemplate(QStringLiteral("church"));
        QVERIFY(presets->currentPath().isEmpty());
        QCOMPARE(opened.last().name, QStringLiteral("Culto"));
        QVERIFY(!opened.last().rundown.items.isEmpty());
        QCOMPARE(presets->parts(), PresetParts{}.names());
    }

    // O modelo "Evento esportivo" saiu: a chave antiga abre o preset vazio.
    void newFromRemovedSportsTemplateOpensEmpty()
    {
        presets->newFromTemplate(QStringLiteral("sports"));
        QVERIFY(presets->currentPath().isEmpty());
        QVERIFY(opened.last().inputs.isEmpty());
    }

    // Vagas de plugin do Culto: com o Meu Hinário e a Bíblia ativos, as letras (9) e o versículo
    // (10) são os inputs dos plugins.
    void newFromTemplateFillsTheChurchSlotsWhenActive()
    {
        activePlugins = {QStringLiteral("br.com.meuhinario"), QStringLiteral("br.com.meuhinario.biblia")};
        presets->newFromTemplate(QStringLiteral("church"));
        const Input *lyrics = inputOf(opened.last(), 9);
        const Input *verse = inputOf(opened.last(), 10);
        QVERIFY(lyrics && verse);
        QCOMPARE(lyrics->kind, InputKind::Plugin);
        QVERIFY(PluginInput::isPlugin(*lyrics, QStringLiteral("br.com.meuhinario")));
        QCOMPARE(PluginInput::typeOf(*lyrics), QStringLiteral("hymnal"));
        QCOMPARE(lyrics->name, QStringLiteral("Letras"));
        QCOMPARE(verse->kind, InputKind::Plugin);
        QVERIFY(PluginInput::isPlugin(*verse, QStringLiteral("br.com.meuhinario.biblia")));
        QCOMPARE(PluginInput::typeOf(*verse), QStringLiteral("bible"));
        QCOMPARE(verse->name, QStringLiteral("Versículo"));
    }

    void newFromTemplateKeepsThePlaceholderWhenInactive()
    {
        activePlugins = {QStringLiteral("io.fourclip.placar")};
        presets->newFromTemplate(QStringLiteral("church"));
        for (InputId id : {9, 10}) {
            const Input *input = inputOf(opened.last(), id);
            QVERIFY(input);
            QCOMPARE(input->kind, InputKind::Title);
        }
        QCOMPARE(inputOf(opened.last(), 9)->name, QStringLiteral("Letras"));
    }

    void suggestedPathCleansTheName()
    {
        const QString suggested = presets->suggestedPath(dir->path(), QStringLiteral("Culto: 10/11"));
        QVERIFY(suggested.endsWith(QStringLiteral("Culto 10 11.4clip")));
    }

    // --- Configurações › Geral: "Abrir último preset ao iniciar" ---

    // A mesma marca do "Abrir ao iniciar" da tela de presets, sem uma segunda opção.
    void openLastAtStartupMarksTheCurrentPreset()
    {
        const QString file = path(QStringLiteral("domingo"));
        QVERIFY(presets->saveAs(file, QStringLiteral("Domingo"), {}));
        QVariantMap startup = presets->startupPreset();
        QVERIFY(!startup.value(QStringLiteral("on")).toBool());
        QCOMPARE(startup.value(QStringLiteral("name")).toString(), QStringLiteral("Domingo"));

        QSignalSpy changed(presets.get(), &PresetsController::startupPresetChanged);
        presets->setOpenLastAtStartup(true);
        QVERIFY(changed.count() >= 1);
        startup = presets->startupPreset();
        QVERIFY(startup.value(QStringLiteral("on")).toBool());
        QCOMPARE(startup.value(QStringLiteral("path")).toString(), file);
        QVERIFY(presets->recent().first().toMap().value(QStringLiteral("autoOpen")).toBool());

        presets->setOpenLastAtStartup(false);
        QVERIFY(!presets->startupPreset().value(QStringLiteral("on")).toBool());
        QVERIFY(!presets->recent().first().toMap().value(QStringLiteral("autoOpen")).toBool());
    }

    // Já marcado na tela de presets: ligar de novo não troca qual abre.
    void openLastAtStartupKeepsTheMarkedPreset()
    {
        const QString fixed = path(QStringLiteral("fixo"));
        QVERIFY(presets->saveAs(fixed, QStringLiteral("Fixo"), {}));
        presets->setAutoOpen(fixed, true);
        QVERIFY(presets->saveAs(path(QStringLiteral("outro")), QStringLiteral("Outro"), {}));

        presets->setOpenLastAtStartup(true);
        QCOMPARE(presets->startupPreset().value(QStringLiteral("name")).toString(), QStringLiteral("Fixo"));
    }

    // Desligado: nada abre, mas a página mostra qual abriria se ligar.
    void startupOffStillNamesTheLastPreset()
    {
        const QString file = path(QStringLiteral("domingo"));
        QVERIFY(presets->saveAs(file, QStringLiteral("Domingo"), {}));
        const QVariantMap startup = presets->startupPreset();
        QVERIFY(!startup.value(QStringLiteral("on")).toBool());
        QCOMPARE(startup.value(QStringLiteral("path")).toString(), file);
        QVERIFY(startup.value(QStringLiteral("missingName")).toString().isEmpty());
    }

    // O marcado foi apagado ou movido no Finder: não abre, então não aparece como ligado.
    void markedPresetThatVanishedIsNotOn()
    {
        const QString gone = path(QStringLiteral("antigo"));
        QVERIFY(presets->saveAs(gone, QStringLiteral("Antigo"), {}));
        presets->setAutoOpen(gone, true);
        const QString other = path(QStringLiteral("novo"));
        QVERIFY(presets->saveAs(other, QStringLiteral("Novo"), {}));
        QVERIFY(QFile::remove(gone));

        QVariantMap startup = presets->startupPreset();
        QVERIFY(!startup.value(QStringLiteral("on")).toBool());
        QCOMPARE(startup.value(QStringLiteral("missingName")).toString(), QStringLiteral("antigo"));
        QCOMPARE(startup.value(QStringLiteral("path")).toString(), other);
        QVERIFY(!presets->openAtStartup());

        // Ligar de novo troca a marca velha pelo último preset.
        presets->setOpenLastAtStartup(true);
        startup = presets->startupPreset();
        QVERIFY(startup.value(QStringLiteral("on")).toBool());
        QCOMPARE(startup.value(QStringLiteral("path")).toString(), other);
        QVERIFY(startup.value(QStringLiteral("missingName")).toString().isEmpty());
    }

    void openLastAtStartupWithoutPresetsDoesNothing()
    {
        presets->setOpenLastAtStartup(true);
        const QVariantMap startup = presets->startupPreset();
        QVERIFY(!startup.value(QStringLiteral("on")).toBool());
        QVERIFY(startup.value(QStringLiteral("path")).toString().isEmpty());
        QVERIFY(!presets->openAtStartup());
    }
    // --- Partes opcionais (transmissão, atalhos, saídas e multiview) ---

    void savedPresetKeepsOnlyTheChosenParts()
    {
        QSignalSpy changed(presets.get(), &PresetsController::partsChanged);
        const QString file = path(QStringLiteral("parcial"));
        QVERIFY(presets->saveAs(file, QStringLiteral("Parcial"), {}, {QStringLiteral("streaming")}));
        QCOMPARE(changed.count(), 1);
        QCOMPARE(presets->parts(), QStringList{QStringLiteral("streaming")});
        QJsonObject root = rootOf(file);
        QCOMPARE(root.value(QStringLiteral("parts")).toVariant().toStringList(), QStringList{QStringLiteral("streaming")});
        QVERIFY(root.contains(QStringLiteral("streaming")));
        QVERIFY(!root.contains(QStringLiteral("shortcuts")));
        QVERIFY(!root.contains(QStringLiteral("outputs")));

        // Cmd+S (e o salvamento automático) continuam guardando só o que foi escolhido.
        QVERIFY(presets->save());
        root = rootOf(file);
        QVERIFY(!root.contains(QStringLiteral("outputs")));
    }

    void openingAPresetBringsItsParts()
    {
        const QString file = path(QStringLiteral("saidas"));
        QVERIFY(presets->saveAs(file, QStringLiteral("Saídas"), {}, {QStringLiteral("outputs")}));

        presets->newFromTemplate(QStringLiteral("empty"));
        QCOMPARE(presets->parts(), PresetParts{}.names()); // modelo novo guarda tudo

        QSignalSpy changed(presets.get(), &PresetsController::partsChanged);
        QVERIFY(presets->openPreset(file));
        QCOMPARE(presets->parts(), QStringList{QStringLiteral("outputs")});
        QCOMPARE(changed.count(), 1);
        QVERIFY(opened.last().streaming == StreamSettings{}); // fora do preset: padrão
        QVERIFY(opened.last().shortcuts.isEmpty());
    }

    void presetWithoutPartsOpensWithEveryPart()
    {
        const QString file = path(QStringLiteral("antigo"));
        QFile writer(file);
        QVERIFY(writer.open(QIODevice::WriteOnly));
        writer.write(R"({"fourclip": 1, "name": "Antigo",
            "streaming": {"destinations": [{"id": "d1", "service": "youtube"}]}})");
        writer.close();
        QVERIFY(presets->saveAs(path(QStringLiteral("vazio")), QStringLiteral("Vazio"), {}, {}));
        QVERIFY(presets->parts().isEmpty());

        QVERIFY(presets->openPreset(file));
        QCOMPARE(presets->parts(), PresetParts{}.names());
        QCOMPARE(opened.last().streaming.destinations.size(), 1);
    }

    // Salvar como que falha (pasta que não existe) ou que o treino recusa não troca as partes: o
    // Cmd+S e o salvamento automático seguintes continuam gravando o preset como ele era.
    void failedSaveAsKeepsTheParts()
    {
        const QString file = path(QStringLiteral("domingo"));
        QVERIFY(presets->saveAs(file, QStringLiteral("Domingo"), {}));
        QSignalSpy failed(presets.get(), &PresetsController::failed);
        const QString nowhere = dir->filePath(QStringLiteral("domingo.4clip/dentro/Outro.4clip"));
        QVERIFY(!presets->saveAs(nowhere, QStringLiteral("Outro"), {}, {QStringLiteral("outputs")}));
        QCOMPARE(failed.count(), 1);
        QCOMPARE(presets->parts(), PresetParts{}.names());
        QCOMPARE(presets->currentPath(), file);
        QVERIFY(presets->save());
        const QJsonObject root = rootOf(file);
        QVERIFY(root.contains(QStringLiteral("streaming")));
        QVERIFY(root.contains(QStringLiteral("shortcuts")));
        QVERIFY(root.contains(QStringLiteral("outputs")));
    }

    void saveAsRefusedInTrainingKeepsTheParts()
    {
        TrainingMode training;
        training.setActive(true);
        presets->setTrainingMode(&training);
        QVERIFY(!presets->saveAs(path(QStringLiteral("treino")), QStringLiteral("Treino"), {}, {}));
        QCOMPARE(presets->parts(), PresetParts{}.names());
        presets->setTrainingMode(nullptr);
    }

    // Preset sem a transmissão: o destino criado com ele aberto não vai para o arquivo até o
    // operador incluir a parte (aviso "Este preset não guarda…" nas telas).
    void partLeftOutIsSavedOnlyAfterIncluding()
    {
        const QString file = path(QStringLiteral("sem-transmissao"));
        QVERIFY(presets->saveAs(file, QStringLiteral("Sem transmissão"), {}, {QStringLiteral("shortcuts")}));
        MemorySecretStore secrets;
        StreamingController streaming(&secrets, keepChosenMix);
        streaming.addDestination(QStringLiteral("youtube"));
        current.streaming = streaming.settings();
        QVERIFY(presets->save());
        QVERIFY(!rootOf(file).contains(QStringLiteral("streaming")));

        QSignalSpy changed(presets.get(), &PresetsController::partsChanged);
        presets->includePart(QStringLiteral("streaming"));
        presets->includePart(QStringLiteral("streaming"));
        QCOMPARE(changed.count(), 1);
        QVERIFY(presets->save());
        const QJsonObject root = rootOf(file);
        QCOMPARE(root.value(QStringLiteral("streaming")).toObject().value(QStringLiteral("destinations")).toArray().size(), 1);
        QVERIFY(root.contains(QStringLiteral("shortcuts")));
        QVERIFY(!root.contains(QStringLiteral("outputs")));
    }

    void streamingKeyNeverGoesIntoThePresetFile()
    {
        MemorySecretStore secrets;
        StreamingController streaming(&secrets, keepChosenMix);
        const QString id = streaming.addDestination(QStringLiteral("youtube"));
        streaming.setKey(id, QStringLiteral("chave-super-secreta-42"));
        current.streaming = streaming.settings();

        const QString file = path(QStringLiteral("transmissao"));
        QVERIFY(presets->saveAs(file, QStringLiteral("Transmissão"), {}));
        const QByteArray bytes = contents(file);
        QVERIFY(bytes.contains(id.toUtf8()));
        QVERIFY(!bytes.contains("chave-super-secreta-42"));

        // Ao abrir, o destino volta pelo id e a chave continua no cofre.
        QVERIFY(presets->openPreset(file));
        QCOMPARE(opened.last().streaming.destinations.first().id, id);
        streaming.reset(opened.last().streaming);
        QVERIFY(streaming.hasKey(id));
    }

    // O tour devolve o projeto montado pelo App, que não sabe as partes: elas ficam como estavam.
    void reopenKeepsTheParts()
    {
        QVERIFY(presets->saveAs(path(QStringLiteral("atalhos")), QStringLiteral("Atalhos"), {}, {QStringLiteral("shortcuts")}));
        presets->reopen(makeDemoProject(), {});
        QCOMPARE(presets->parts(), QStringList{QStringLiteral("shortcuts")});
    }
};

QTEST_GUILESS_MAIN(TestPresetsController)
#include "tst_presetscontroller.moc"
