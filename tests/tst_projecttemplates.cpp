#include "ProjectSerializer.h"
#include "ProjectTemplates.h"

#include <QSet>
#include <QStringList>
#include <QTest>

#include <algorithm>

using namespace take;

// Modelos de preset: a lista por tipo de evento e a consistência de todo modelo do registro
// (ids, abas, overlays, roteiro, saídas desligadas, um só canal no aparelho padrão).
class TestProjectTemplates : public QObject
{
    Q_OBJECT

private:
    static const ProjectTemplate *find(const QList<ProjectTemplate> &list, const QString &key)
    {
        for (const ProjectTemplate &model : list) {
            if (model.key == key)
                return &model;
        }
        return nullptr;
    }

    static const Input *inputOf(const Project &project, InputId id)
    {
        for (const Input &input : project.inputs) {
            if (input.id == id)
                return &input;
        }
        return nullptr;
    }

    static bool isNoneOrInput(const Project &project, InputId id)
    {
        return id == NoInput || inputOf(project, id) != nullptr;
    }

    static QStringList eventKeys()
    {
        QStringList keys;
        for (const ProjectTemplate &model : ProjectTemplates::all()) {
            if (model.section == ProjectTemplate::Section::Event)
                keys.append(model.key);
        }
        return keys;
    }

    static void verifyInputsAndGroups(const Project &project)
    {
        QSet<QString> groupKeys;
        for (const Group &group : project.groups)
            groupKeys.insert(group.key);
        QSet<InputId> ids;
        for (const Input &input : project.inputs) {
            QVERIFY(input.id > 0);
            QVERIFY2(!ids.contains(input.id), qPrintable(input.name));
            ids.insert(input.id);
            for (const QString &group : input.groups)
                QVERIFY2(groupKeys.contains(group), qPrintable(group));
        }
    }

    static void verifyOnAir(const Project &project)
    {
        QVERIFY(isNoneOrInput(project, project.program));
        QVERIFY(isNoneOrInput(project, project.preview));
        for (InputId overlay : project.overlays)
            QVERIFY(isNoneOrInput(project, overlay));
    }

    static void verifyRundown(const Project &project)
    {
        const Rundown &rundown = project.rundown;
        QSet<RundownBlockId> finished;
        RundownBlockId current = NoBlock;
        for (const RundownItem &item : rundown.items) {
            QVERIFY(inputOf(project, item.input));
            QVERIFY(rundown.block(item.block));
            if (item.block != current) {
                QVERIFY2(!finished.contains(item.block), "itens do bloco precisam ficar seguidos");
                finished.insert(current);
                current = item.block;
            }
        }
    }

    static void verifyOutputsAndAudio(const Project &project)
    {
        for (const ExternalOutput &output : project.outputs.outputs)
            QVERIFY(!output.active);
        int onDefault = 0;
        for (const AudioChannel &channel : project.audioChannels)
            onDefault += channel.device == QLatin1String("default") ? 1 : 0;
        QVERIFY(onDefault <= 1);
        QVERIFY(!project.audioChannels.isEmpty());
    }

    static void verifySameInputs(const Project &reopened, const Project &original)
    {
        QCOMPARE(reopened.inputs.size(), original.inputs.size());
        for (int i = 0; i < original.inputs.size(); ++i) {
            const Input &before = original.inputs.at(i);
            const Input &after = reopened.inputs.at(i);
            QCOMPARE(after.id, before.id);
            QCOMPARE(after.name, before.name);
            QCOMPARE(after.kind, before.kind);
            QCOMPARE(after.detail, before.detail);
            QCOMPARE(after.slide.title, before.slide.title);
            QCOMPARE(after.slide.body, before.slide.body);
            QCOMPARE(after.groups, before.groups);
            QCOMPARE(after.settings, before.settings);
        }
    }

    static void verifySameAudio(const Project &reopened, const Project &original)
    {
        QCOMPARE(reopened.audioChannels.size(), original.audioChannels.size());
        for (int i = 0; i < original.audioChannels.size(); ++i) {
            const AudioChannel &before = original.audioChannels.at(i);
            const AudioChannel &after = reopened.audioChannels.at(i);
            QCOMPARE(after.name, before.name);
            QCOMPARE(after.device, before.device);
            QCOMPARE(after.mixes, before.mixes);
            QCOMPARE(after.master, before.master);
        }
    }

private slots:
    void eventTemplatesComeInOrder()
    {
        const QStringList expected{QStringLiteral("church"), QStringLiteral("sports"), QStringLiteral("conference"),
                                   QStringLiteral("wedding"), QStringLiteral("podcast")};
        QCOMPARE(eventKeys(), expected);
    }

    // Os modelos que já existiam continuam, em "Outros modelos".
    void earlierTemplatesStay()
    {
        const QList<ProjectTemplate> list = ProjectTemplates::all();
        for (const char *key : {"twoCameras", "simpleStream"}) {
            const ProjectTemplate *model = find(list, QLatin1String(key));
            QVERIFY2(model, key);
            QCOMPARE(model->section, ProjectTemplate::Section::Basic);
        }
        QCOMPARE(find(list, QStringLiteral("sample"))->section, ProjectTemplate::Section::Example);
        QCOMPARE(list.first().key, QStringLiteral("empty"));
    }

    // O preset vazio tem seção própria ("Começar"): o QML separa as listas só pela seção.
    void onlyEmptyStartsTheColumn()
    {
        QStringList start;
        for (const ProjectTemplate &model : ProjectTemplates::all()) {
            if (model.section == ProjectTemplate::Section::Start)
                start.append(model.key);
        }
        QCOMPARE(start, QStringList{QStringLiteral("empty")});
    }

    void sectionKeys()
    {
        QCOMPARE(ProjectTemplates::sectionKey(ProjectTemplate::Section::Start), QStringLiteral("start"));
        QCOMPARE(ProjectTemplates::sectionKey(ProjectTemplate::Section::Basic), QStringLiteral("basic"));
        QCOMPARE(ProjectTemplates::sectionKey(ProjectTemplate::Section::Event), QStringLiteral("event"));
        QCOMPARE(ProjectTemplates::sectionKey(ProjectTemplate::Section::Example), QStringLiteral("example"));
    }

    void everyTemplateIsConsistent_data()
    {
        QTest::addColumn<QString>("key");
        for (const ProjectTemplate &model : ProjectTemplates::all())
            QTest::newRow(qPrintable(model.key)) << model.key;
    }

    void everyTemplateIsConsistent()
    {
        QFETCH(QString, key);
        const Project project = ProjectTemplates::create(key);
        QVERIFY(!project.name.isEmpty());
        verifyInputsAndGroups(project);
        verifyOnAir(project);
        verifyRundown(project);
        verifyOutputsAndAudio(project);
        const QList<ProjectTemplate> list = ProjectTemplates::all();
        const ProjectTemplate *model = find(list, key);
        QVERIFY(model);
        if (model->section == ProjectTemplate::Section::Event)
            QCOMPARE(project.name, model->name);
    }

    void everyTemplateSurvivesSaveAndOpen_data() { everyTemplateIsConsistent_data(); }

    void everyTemplateSurvivesSaveAndOpen()
    {
        QFETCH(QString, key);
        const Project original = ProjectTemplates::create(key);
        Project reopened;
        QString error;
        const QByteArray json = ProjectSerializer::toJson(original);
        QVERIFY2(ProjectSerializer::fromJson(json, &reopened, &error), qPrintable(error));
        verifySameInputs(reopened, original);
        verifySameAudio(reopened, original);
        QCOMPARE(reopened.groups.size(), original.groups.size());
        QCOMPARE(reopened.format.fps, original.format.fps);
        QCOMPARE(reopened.program, original.program);
        QCOMPARE(reopened.preview, original.preview);
        QCOMPARE(reopened.overlays, original.overlays);
        QCOMPARE(reopened.rundown, original.rundown);
        QCOMPARE(reopened.recording.multiCorder.replayEnabled, original.recording.multiCorder.replayEnabled);
        QVERIFY(reopened.streaming == original.streaming);
        QVERIFY(reopened.outputs == original.outputs);
    }

    void eventTemplatesOpenOnAir()
    {
        for (const QString &key : eventKeys()) {
            const Project project = ProjectTemplates::create(key);
            const Input *program = inputOf(project, project.program);
            const Input *preview = inputOf(project, project.preview);
            QVERIFY2(program && preview, qPrintable(key));
            QCOMPARE(program->kind, InputKind::Camera);
            QCOMPARE(program->settings.value(QStringLiteral("device")).toString(), QStringLiteral("default"));
            QCOMPARE(preview->kind, InputKind::Camera);
            QVERIFY(preview->id != program->id);
        }
    }

    void sportsTemplateRunsAt60WithReplay()
    {
        const Project project = ProjectTemplates::create(QStringLiteral("sports"));
        QCOMPARE(project.format.fps, 60.0);
        QVERIFY(project.recording.multiCorder.replayEnabled);
        // O placar fica pronto na aba Grafismos; o operador o liga num overlay quando quiser.
        const auto scoreboard = std::find_if(project.inputs.cbegin(), project.inputs.cend(), [](const Input &input) {
            return input.name == QLatin1String("Placar");
        });
        QVERIFY(scoreboard != project.inputs.cend());
        QCOMPARE(scoreboard->kind, InputKind::Title);
        QCOMPARE(scoreboard->groups, QStringList{QStringLiteral("graphics")});
    }

    // Nada por cima do program ao abrir: título é tela cheia e imagem sem arquivo escreve
    // "sem arquivo" no canto; os dois iriam para a transmissão.
    void eventTemplatesOpenWithoutOverlays()
    {
        for (const QString &key : eventKeys()) {
            const Project project = ProjectTemplates::create(key);
            for (InputId overlay : project.overlays)
                QVERIFY2(overlay == NoInput, qPrintable(key));
        }
    }

    void podcastSendsProgramToVirtualCamera()
    {
        const Project project = ProjectTemplates::create(QStringLiteral("podcast"));
        int virtualCameras = 0;
        for (const ExternalOutput &output : project.outputs.outputs) {
            if (output.destination.kind != OutputDestination::Kind::VirtualCamera)
                continue;
            ++virtualCameras;
            QCOMPARE(output.source, OutputSource::program());
            QVERIFY(!output.active);
        }
        QCOMPARE(virtualCameras, 1);
    }

    void weddingRecordsWithTheStream()
    {
        QVERIFY(ProjectTemplates::create(QStringLiteral("wedding")).streaming.recordWithStream);
    }

    void churchTemplateHasRundownBlocks()
    {
        const Project project = ProjectTemplates::create(QStringLiteral("church"));
        QCOMPARE(project.name, QStringLiteral("Culto"));
        QStringList names;
        for (const RundownBlock &block : project.rundown.blocks)
            names.append(block.name);
        QCOMPARE(names, (QStringList{QStringLiteral("Abertura"), QStringLiteral("Louvor"), QStringLiteral("Palavra"),
                                     QStringLiteral("Avisos"), QStringLiteral("Encerramento")}));
    }

    // Sem plugin no modelo: o core não sabe se o Meu Hinário ou o Placar estão ativos (quem abre
    // o modelo preenche as vagas de plugin).
    void eventTemplatesHaveNoPluginInputs()
    {
        for (const QString &key : eventKeys()) {
            for (const Input &input : ProjectTemplates::create(key).inputs)
                QVERIFY2(input.kind != InputKind::Plugin, qPrintable(key));
        }
    }

    // As vagas de plugin (TemplatePluginSlots) apontam para inputs que o modelo cria, com o
    // plugin e o tipo preenchidos; só o esportivo tem vaga (o placar).
    void pluginSlotsPointToExistingInputs()
    {
        for (const ProjectTemplate &model : ProjectTemplates::all()) {
            const Project project = ProjectTemplates::create(model.key);
            for (const TemplatePluginSlot &slot : ProjectTemplates::pluginSlots(model.key)) {
                QVERIFY2(inputOf(project, slot.placeholder), qPrintable(model.key));
                QVERIFY2(!slot.plugin.isEmpty() && !slot.type.isEmpty(), qPrintable(model.key));
            }
        }
        const QList<TemplatePluginSlot> sports = ProjectTemplates::pluginSlots(QStringLiteral("sports"));
        QCOMPARE(sports.size(), 1);
        QCOMPARE(sports.first().plugin, QStringLiteral("app.take.placar"));
        QCOMPARE(sports.first().type, QStringLiteral("scoreboard"));
        QVERIFY(ProjectTemplates::pluginSlots(QStringLiteral("church")).isEmpty());
        QVERIFY(ProjectTemplates::pluginSlots(QStringLiteral("nope")).isEmpty());
    }

    void unknownKeyGivesEmpty()
    {
        QVERIFY(ProjectTemplates::create(QStringLiteral("empty")).inputs.isEmpty());
        QVERIFY(ProjectTemplates::create(QStringLiteral("nope")).inputs.isEmpty());
        QCOMPARE(ProjectTemplates::create(QStringLiteral("nope")).name,
                 ProjectTemplates::create(QStringLiteral("empty")).name);
    }
};

QTEST_GUILESS_MAIN(TestProjectTemplates)
#include "tst_projecttemplates.moc"
