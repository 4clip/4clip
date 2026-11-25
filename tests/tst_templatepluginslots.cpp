#include "PluginInput.h"
#include "ProjectSerializer.h"
#include "ProjectTemplates.h"
#include "TemplatePluginSlot.h"

#include <QStringList>
#include <QTest>

using namespace fourclip;

// Vagas de plugin dos modelos de preset (hoje as do Culto): o substituto do core vira o input do
// plugin só com o plugin ativo, mantendo id, nome, abas e a posição na grade.
class TestTemplatePluginSlots : public QObject
{
    Q_OBJECT

private:
    static inline const QString Church = QStringLiteral("church");
    static inline const QString MeuHinario = QStringLiteral("br.com.meuhinario");
    static inline const QString Biblia = QStringLiteral("br.com.meuhinario.biblia");
    static inline const QString Placar = QStringLiteral("io.fourclip.placar"); // só como "outro plugin"
    static inline const QString HymnalType = QStringLiteral("hymnal");
    static inline const QString BibleType = QStringLiteral("bible");
    static constexpr InputId LyricsInput = 9;
    static constexpr InputId VerseInput = 10;

    static TemplatePluginSlots::IsActive activeOnly(const QStringList &plugins)
    {
        return [plugins](const QString &pluginId) { return plugins.contains(pluginId); };
    }

    static int indexOf(const Project &project, InputId id)
    {
        for (int index = 0; index < project.inputs.size(); ++index) {
            if (project.inputs.at(index).id == id)
                return index;
        }
        return -1;
    }

    static const Input &inputOf(const Project &project, InputId id) { return project.inputs.at(indexOf(project, id)); }

    static Project churchWith(const TemplatePluginSlots::IsActive &isActive)
    {
        Project project = ProjectTemplates::create(Church);
        TemplatePluginSlots::apply(project, ProjectTemplates::pluginSlots(Church), isActive);
        return project;
    }

    // O substituto `id` virou o input `type` do plugin, no mesmo lugar e com o mesmo nome e abas.
    static void verifyTaken(InputId id, const QString &plugin, const QString &type, const QString &detail)
    {
        const Project original = ProjectTemplates::create(Church);
        const Project project = churchWith(activeOnly({plugin}));
        const int index = indexOf(project, id);
        QCOMPARE(index, indexOf(original, id)); // mesma posição na grade
        const Input &input = project.inputs.at(index);
        const Input &placeholder = original.inputs.at(index);
        QCOMPARE(input.kind, InputKind::Plugin);
        QVERIFY(PluginInput::isValid(input));
        QVERIFY(PluginInput::isPlugin(input, plugin));
        QCOMPARE(PluginInput::typeOf(input), type);
        QVERIFY(PluginInput::stateOf(input).isEmpty()); // o plugin usa os padrões dele
        QCOMPARE(input.name, placeholder.name);
        QCOMPARE(input.groups, placeholder.groups);
        QVERIFY(input.slide.isEmpty());
        QCOMPARE(input.detail, detail);
    }

private slots:
    void activeHymnalTakesTheLyrics()
    {
        verifyTaken(LyricsInput, MeuHinario, HymnalType, QStringLiteral("Hinário · Meu Hinário"));
    }

    void activeBibleTakesTheVerse()
    {
        verifyTaken(VerseInput, Biblia, BibleType, QStringLiteral("Bíblia · Bíblia"));
    }

    void eachPluginTakesOnlyItsSlot()
    {
        const Project hymnalOnly = churchWith(activeOnly({MeuHinario}));
        QCOMPARE(inputOf(hymnalOnly, LyricsInput).kind, InputKind::Plugin);
        QCOMPARE(inputOf(hymnalOnly, VerseInput).kind, InputKind::Title);
        const Project bibleOnly = churchWith(activeOnly({Biblia}));
        QCOMPARE(inputOf(bibleOnly, LyricsInput).kind, InputKind::Title);
        QCOMPARE(inputOf(bibleOnly, VerseInput).kind, InputKind::Plugin);
    }

    void onlyThePlaceholdersChange()
    {
        const Project original = ProjectTemplates::create(Church);
        const Project project = churchWith(activeOnly({MeuHinario, Biblia}));
        QCOMPARE(project.inputs.size(), original.inputs.size());
        for (int index = 0; index < project.inputs.size(); ++index) {
            const Input &input = project.inputs.at(index);
            QCOMPARE(input.id, original.inputs.at(index).id);
            if (input.id != LyricsInput && input.id != VerseInput)
                QCOMPARE(input.kind, original.inputs.at(index).kind);
        }
        QCOMPARE(project.program, original.program);
        QCOMPARE(project.preview, original.preview);
        QCOMPARE(project.overlays, original.overlays); // continua sem overlay ligado
        QCOMPARE(project.groups.size(), original.groups.size());
        QCOMPARE(project.rundown, original.rundown); // os itens continuam apontando para 9 e 10
    }

    void inactivePluginsChangeNothing()
    {
        const Project original = ProjectTemplates::create(Church);
        for (const auto &isActive : {activeOnly({}), activeOnly({Placar}), TemplatePluginSlots::IsActive()}) {
            const Project project = churchWith(isActive);
            for (InputId id : {LyricsInput, VerseInput}) {
                const Input &input = inputOf(project, id);
                QCOMPARE(input.kind, InputKind::Title);
                QCOMPARE(input.slide.title, inputOf(original, id).slide.title);
                QCOMPARE(input.settings, inputOf(original, id).settings);
            }
        }
    }

    void slotForMissingInputIsIgnored()
    {
        Project project = ProjectTemplates::create(Church);
        const int count = int(project.inputs.size());
        TemplatePluginSlots::apply(project, {{99, MeuHinario, HymnalType, {}, {}}}, activeOnly({MeuHinario}));
        QCOMPARE(int(project.inputs.size()), count);
        for (const Input &input : project.inputs)
            QVERIFY(input.kind != InputKind::Plugin);
    }

    void stateGoesToTheInput()
    {
        Project project = ProjectTemplates::create(Church);
        const QVariantMap state{{QStringLiteral("presentation"), QStringLiteral("main")}};
        TemplatePluginSlots::apply(project, {{LyricsInput, MeuHinario, HymnalType, {}, state}},
                                   activeOnly({MeuHinario}));
        QCOMPARE(PluginInput::stateOf(inputOf(project, LyricsInput)), state);
    }

    void savedAndReopenedStaysTheSame()
    {
        const Project project = churchWith(activeOnly({MeuHinario, Biblia}));
        Project reopened;
        QString error;
        QVERIFY2(ProjectSerializer::fromJson(ProjectSerializer::toJson(project), &reopened, &error), qPrintable(error));
        for (InputId id : {LyricsInput, VerseInput}) {
            const Input &before = inputOf(project, id);
            const int index = indexOf(reopened, id);
            QVERIFY(index >= 0);
            const Input &after = reopened.inputs.at(index);
            QCOMPARE(after.kind, InputKind::Plugin);
            QCOMPARE(after.name, before.name);
            QCOMPARE(after.groups, before.groups);
            QCOMPARE(PluginInput::pluginOf(after), PluginInput::pluginOf(before));
            QCOMPARE(PluginInput::typeOf(after), PluginInput::typeOf(before));
        }
    }
};

QTEST_GUILESS_MAIN(TestTemplatePluginSlots)
#include "tst_templatepluginslots.moc"
