#include "PluginInput.h"
#include "ProjectSerializer.h"
#include "ProjectTemplates.h"
#include "TemplatePluginSlot.h"

#include <QStringList>
#include <QTest>

using namespace take;

// Vagas de plugin dos modelos de preset: o substituto do core vira o input do plugin só com o
// plugin ativo, mantendo id, nome, abas e a posição na grade.
class TestTemplatePluginSlots : public QObject
{
    Q_OBJECT

private:
    static inline const QString Placar = QStringLiteral("app.take.placar");
    static constexpr InputId ScoreboardInput = 4;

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

    static Project sportsWith(const TemplatePluginSlots::IsActive &isActive)
    {
        Project project = ProjectTemplates::create(QStringLiteral("sports"));
        TemplatePluginSlots::apply(project, ProjectTemplates::pluginSlots(QStringLiteral("sports")), isActive);
        return project;
    }

private slots:
    void activePluginTakesThePlaceholder()
    {
        const Project original = ProjectTemplates::create(QStringLiteral("sports"));
        const Project project = sportsWith(activeOnly({Placar}));
        const int index = indexOf(project, ScoreboardInput);
        QCOMPARE(index, indexOf(original, ScoreboardInput)); // mesma posição na grade
        const Input &scoreboard = project.inputs.at(index);
        const Input &placeholder = original.inputs.at(index);
        QCOMPARE(scoreboard.kind, InputKind::Plugin);
        QVERIFY(PluginInput::isValid(scoreboard));
        QVERIFY(PluginInput::isPlugin(scoreboard, Placar));
        QCOMPARE(PluginInput::typeOf(scoreboard), QStringLiteral("scoreboard"));
        QVERIFY(PluginInput::stateOf(scoreboard).isEmpty()); // o plugin usa os padrões dele
        QCOMPARE(scoreboard.name, placeholder.name);
        QCOMPARE(scoreboard.groups, placeholder.groups);
        QVERIFY(scoreboard.slide.isEmpty());
        QVERIFY(!scoreboard.detail.isEmpty());
    }

    void onlyThePlaceholderChanges()
    {
        const Project original = ProjectTemplates::create(QStringLiteral("sports"));
        const Project project = sportsWith(activeOnly({Placar}));
        QCOMPARE(project.inputs.size(), original.inputs.size());
        for (int index = 0; index < project.inputs.size(); ++index) {
            const Input &input = project.inputs.at(index);
            QCOMPARE(input.id, original.inputs.at(index).id);
            if (input.id != ScoreboardInput)
                QCOMPARE(input.kind, original.inputs.at(index).kind);
        }
        QCOMPARE(project.program, original.program);
        QCOMPARE(project.preview, original.preview);
        QCOMPARE(project.overlays, original.overlays); // continua sem overlay ligado
        QCOMPARE(project.groups.size(), original.groups.size());
    }

    void inactivePluginChangesNothing()
    {
        const Project original = ProjectTemplates::create(QStringLiteral("sports"));
        for (const auto &isActive : {activeOnly({}), activeOnly({QStringLiteral("app.take.meuhinario")}),
                                     TemplatePluginSlots::IsActive()}) {
            const Project project = sportsWith(isActive);
            const Input &scoreboard = project.inputs.at(indexOf(project, ScoreboardInput));
            QCOMPARE(scoreboard.kind, InputKind::Title);
            QCOMPARE(scoreboard.slide.title, original.inputs.at(indexOf(original, ScoreboardInput)).slide.title);
            QCOMPARE(scoreboard.settings, original.inputs.at(indexOf(original, ScoreboardInput)).settings);
        }
    }

    void slotForMissingInputIsIgnored()
    {
        Project project = ProjectTemplates::create(QStringLiteral("sports"));
        const int count = int(project.inputs.size());
        TemplatePluginSlots::apply(project, {{99, Placar, QStringLiteral("scoreboard"), {}, {}}}, activeOnly({Placar}));
        QCOMPARE(int(project.inputs.size()), count);
        for (const Input &input : project.inputs)
            QVERIFY(input.kind != InputKind::Plugin);
    }

    void stateGoesToTheInput()
    {
        Project project = ProjectTemplates::create(QStringLiteral("sports"));
        const QVariantMap state{{QStringLiteral("layout"), QStringLiteral("full")}};
        TemplatePluginSlots::apply(project, {{ScoreboardInput, Placar, QStringLiteral("scoreboard"), {}, state}},
                                   activeOnly({Placar}));
        QCOMPARE(PluginInput::stateOf(project.inputs.at(indexOf(project, ScoreboardInput))), state);
    }

    void savedAndReopenedStaysTheSame()
    {
        const Project project = sportsWith(activeOnly({Placar}));
        Project reopened;
        QString error;
        QVERIFY2(ProjectSerializer::fromJson(ProjectSerializer::toJson(project), &reopened, &error), qPrintable(error));
        const Input &before = project.inputs.at(indexOf(project, ScoreboardInput));
        const int index = indexOf(reopened, ScoreboardInput);
        QVERIFY(index >= 0);
        const Input &after = reopened.inputs.at(index);
        QCOMPARE(after.kind, InputKind::Plugin);
        QCOMPARE(after.name, before.name);
        QCOMPARE(after.groups, before.groups);
        QCOMPARE(PluginInput::pluginOf(after), Placar);
        QCOMPARE(PluginInput::typeOf(after), QStringLiteral("scoreboard"));
    }
};

QTEST_GUILESS_MAIN(TestTemplatePluginSlots)
#include "tst_templatepluginslots.moc"
