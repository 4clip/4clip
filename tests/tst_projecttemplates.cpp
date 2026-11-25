#include "ProjectSerializer.h"
#include "ProjectTemplates.h"

#include <QSet>
#include <QStringList>
#include <QTest>

using namespace fourclip;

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

    // Nome do bloco do roteiro em que o input aparece; vazio se não aparece.
    static QString blockNameOf(const Project &project, InputId id)
    {
        for (const RundownItem &item : project.rundown.items) {
            if (item.input == id)
                return project.rundown.block(item.block)->name;
        }
        return {};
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
            QCOMPARE(after.slide, before.slide);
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
        const QStringList expected{QStringLiteral("church"), QStringLiteral("conference"), QStringLiteral("wedding"),
                                   QStringLiteral("podcast")};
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

    // O modelo "Evento esportivo" saiu (o 4clip é para igrejas): a chave cai no preset vazio e
    // nenhum modelo conta mais com o Placar.
    void sportsTemplateIsGone()
    {
        const QString sports = QStringLiteral("sports");
        QVERIFY(!find(ProjectTemplates::all(), sports));
        const Project project = ProjectTemplates::create(sports);
        QVERIFY(project.inputs.isEmpty());
        QCOMPARE(project.name, ProjectTemplates::create(QStringLiteral("empty")).name);
        QVERIFY(ProjectTemplates::pluginSlots(sports).isEmpty());
        for (const ProjectTemplate &model : ProjectTemplates::all()) {
            for (const TemplatePluginSlot &slot : ProjectTemplates::pluginSlots(model.key))
                QVERIFY2(slot.plugin != QLatin1String("io.fourclip.placar"), qPrintable(model.key));
        }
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

    // Letras (aba Louvor) e versículo (aba Palavra): os substitutos das vagas do Meu Hinário e da
    // Bíblia, cada um no bloco do roteiro em que é usado.
    void churchTemplateHasLyricsAndVerse()
    {
        const Project project = ProjectTemplates::create(QStringLiteral("church"));
        const Input *lyrics = inputOf(project, 9);
        const Input *verse = inputOf(project, 10);
        QVERIFY(lyrics && verse);
        QCOMPARE(lyrics->name, QStringLiteral("Letras"));
        QCOMPARE(verse->name, QStringLiteral("Versículo"));
        QCOMPARE(lyrics->kind, InputKind::Title);
        QCOMPARE(verse->kind, InputKind::Title);
        QCOMPARE(lyrics->groups, QStringList{QStringLiteral("louvor")});
        QCOMPARE(verse->groups, QStringList{QStringLiteral("palavra")});
        QCOMPARE(blockNameOf(project, 9), QStringLiteral("Louvor"));
        QCOMPARE(blockNameOf(project, 10), QStringLiteral("Palavra"));
    }

    // Os títulos "lower third" dos modelos saem como faixa (SlideLayout::LowerThird), não em tela
    // cheia: ligados como overlay, não cobrem a câmera.
    void lowerThirdInputsUseTheLowerThirdLayout()
    {
        int lowerThirds = 0;
        for (const ProjectTemplate &model : ProjectTemplates::all()) {
            for (const Input &input : ProjectTemplates::create(model.key).inputs) {
                const bool named = input.detail.endsWith(QLatin1String("lower third"));
                QCOMPARE(input.slide.layout == SlideLayout::LowerThird, named);
                lowerThirds += named ? 1 : 0;
            }
        }
        QVERIFY(lowerThirds > 0);
        const Project church = ProjectTemplates::create(QStringLiteral("church"));
        QCOMPARE(inputOf(church, 9)->slide.layout, SlideLayout::LowerThird); // Letras
        QCOMPARE(inputOf(church, 10)->slide.layout, SlideLayout::LowerThird); // Versículo
    }

    // Sem plugin no modelo: o core não sabe se o Meu Hinário ou a Bíblia estão ativos (quem abre
    // o modelo preenche as vagas de plugin).
    void eventTemplatesHaveNoPluginInputs()
    {
        for (const QString &key : eventKeys()) {
            for (const Input &input : ProjectTemplates::create(key).inputs)
                QVERIFY2(input.kind != InputKind::Plugin, qPrintable(key));
        }
    }

    // As vagas de plugin (TemplatePluginSlots) apontam para inputs que o modelo cria, com o
    // plugin e o tipo preenchidos; só o Culto tem vagas (letras e versículo).
    void pluginSlotsPointToExistingInputs()
    {
        for (const ProjectTemplate &model : ProjectTemplates::all()) {
            const Project project = ProjectTemplates::create(model.key);
            for (const TemplatePluginSlot &slot : ProjectTemplates::pluginSlots(model.key)) {
                QVERIFY2(inputOf(project, slot.placeholder), qPrintable(model.key));
                QVERIFY2(!slot.plugin.isEmpty() && !slot.type.isEmpty(), qPrintable(model.key));
            }
        }
        const QList<TemplatePluginSlot> church = ProjectTemplates::pluginSlots(QStringLiteral("church"));
        QCOMPARE(church.size(), 2);
        QCOMPARE(church.at(0).placeholder, InputId(9));
        QCOMPARE(church.at(0).plugin, QStringLiteral("br.com.meuhinario"));
        QCOMPARE(church.at(0).type, QStringLiteral("hymnal"));
        QCOMPARE(church.at(1).placeholder, InputId(10));
        QCOMPARE(church.at(1).plugin, QStringLiteral("br.com.meuhinario.biblia"));
        QCOMPARE(church.at(1).type, QStringLiteral("bible"));
        for (const TemplatePluginSlot &slot : church)
            QVERIFY(!slot.detail.isEmpty());
        for (const ProjectTemplate &model : ProjectTemplates::all()) {
            if (model.key != QLatin1String("church"))
                QVERIFY2(ProjectTemplates::pluginSlots(model.key).isEmpty(), qPrintable(model.key));
        }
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
