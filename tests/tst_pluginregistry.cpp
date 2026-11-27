#include "FakeEngine.h"
#include "InputDraft.h"
#include "InputModel.h"
#include "MemorySecretStore.h"
#include "PluginInput.h"
#include "PluginRegistry.h"
#include "PluginRundownCues.h"
#include "ProjectSerializer.h"
#include "Shortcut.h"

#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

namespace {

const QString PluginId = QStringLiteral("test.plugin");
const QString TypeId = QStringLiteral("thing");
const QString NextAction = QStringLiteral("test.next");
const QString CueAction = QStringLiteral("test.cue");
const QString CuesQuery = QStringLiteral("test.cues");

// Plugin mínimo: registra um tipo, duas ações e guarda o que recebeu.
class FakePlugin final : public plugin::FourclipPlugin
{
public:
    explicit FakePlugin(int apiVersion = plugin::ApiVersion, QString id = PluginId)
        : m_apiVersion(apiVersion)
        , m_id(std::move(id))
    {
    }

    plugin::Manifest manifest() const override
    {
        plugin::Manifest manifest;
        manifest.id = m_id;
        manifest.name = QStringLiteral("Teste");
        manifest.version = QStringLiteral("1.0");
        manifest.apiVersion = m_apiVersion;
        return manifest;
    }

    void activate(plugin::PluginHost &host) override
    {
        m_host = &host;
        plugin::InputType type;
        type.typeId = TypeId;
        type.name = QStringLiteral("Coisa");
        type.nextAction = NextAction;
        type.cardActions = {NextAction};
        type.draftControlsQml = draftControls;
        type.rundownCuesQuery = CuesQuery;
        host.registerInputType(type);
        host.registerAction({NextAction, QStringLiteral("Teste › Próxima"), QStringLiteral("next")});
        host.registerAction({CueAction, QStringLiteral("Teste › Abrir"), QStringLiteral("play"), {QStringLiteral("hymn")},
                             false});
        ++activations;
    }

    void deactivate() override
    {
        m_host = nullptr;
        ++deactivations;
        if (deactivationsAfterRemoval)
            ++*deactivationsAfterRemoval;
    }

    void inputsChanged() override { ++inputsChangedCalls; }
    void frameSizeChanged() override { sizesSeen.append(m_host->frameSize()); }

    bool runAction(const QString &actionId, InputId input) override
    {
        ran.append({actionId, input});
        return true;
    }

    bool runActionWith(const QString &actionId, InputId input, const QVariantMap &params) override
    {
        ranWith.append(params);
        return runAction(actionId, input);
    }

    // Ofertas da Programação: uma boa e duas que o host descarta (ação sem registro, sem rótulo).
    std::optional<QVariantMap> query(const QString &queryId, const QVariantMap &params) override
    {
        if (queryId != CuesQuery)
            return std::nullopt;
        queriedInputs.append(params.value(QStringLiteral("input")).toInt());
        const auto offer = [](const QString &key, const QString &label, const QString &action) {
            return QVariantMap{{QStringLiteral("key"), key},
                               {QStringLiteral("label"), label},
                               {QStringLiteral("action"), action},
                               {QStringLiteral("params"), QVariantMap{{QStringLiteral("hymn"), 15}}}};
        };
        return QVariantMap{{QStringLiteral("cues"),
                            QVariantList{offer(QStringLiteral("hymn:15"), QStringLiteral("Hino 15"), CueAction),
                                         offer(QStringLiteral("hymn:16"), QStringLiteral("Hino 16"),
                                               QStringLiteral("test.missing")),
                                         offer(QStringLiteral("hymn:17"), QString(), CueAction)}}};
    }

    plugin::PluginHost *m_host = nullptr;
    int m_apiVersion;
    QString m_id;
    int activations = 0;
    int deactivations = 0;
    int *deactivationsAfterRemoval = nullptr; // conta mesmo depois de o registro destruir o plugin
    int inputsChangedCalls = 0;
    QList<QSize> sizesSeen; // PluginHost::frameSize lido em cada frameSizeChanged
    QList<QPair<QString, InputId>> ran;
    QList<QVariantMap> ranWith;
    QList<InputId> queriedInputs;
    QUrl draftControls; // InputType::draftControlsQml registrado no activate
};

const QString ExternalId = QStringLiteral("test.external");

QVariantMap describedAs(const PluginRegistry &registry, const QString &pluginId)
{
    for (const QVariant &item : registry.plugins()) {
        if (item.toMap().value(QStringLiteral("id")).toString() == pluginId)
            return item.toMap();
    }
    return {};
}

Input pluginInput(InputId id)
{
    Input input;
    input.id = id;
    input.name = QStringLiteral("Coisa %1").arg(id);
    input.kind = InputKind::Plugin;
    input.settings = PluginInput::settingsFor(PluginId, TypeId, {{QStringLiteral("x"), 1}});
    return input;
}

Input camera(InputId id)
{
    Input input;
    input.id = id;
    input.name = QStringLiteral("Câmera");
    input.kind = InputKind::Camera;
    return input;
}

} // namespace

// Registro de plugins: ativação guardada, versão da API, escopo de inputs e segredos, ações
// (atalhos, cartões, setas) e o input de plugin no domínio (rascunho, preset).
class TestPluginRegistry : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir dir;
    std::unique_ptr<QSettings> settings;
    std::unique_ptr<FakeEngine> engine;
    std::unique_ptr<InputModel> inputs;
    MemorySecretStore secrets;
    QList<InputId> onAir;
    QList<InputId> live;
    std::unique_ptr<PluginRegistry> registry;
    FakePlugin *plugin = nullptr;

    void build(int apiVersion = plugin::ApiVersion)
    {
        registry.reset();
        PluginContext::Services services;
        services.inputs = inputs.get();
        services.engine = engine.get();
        services.secrets = &secrets;
        services.storageRoot = dir.filePath(QStringLiteral("plugins"));
        services.onAir = [this] { return onAir; };
        services.live = [this] { return live; };
        registry = std::make_unique<PluginRegistry>(settings.get(), services);
        auto owned = std::make_unique<FakePlugin>(apiVersion);
        plugin = owned.get();
        registry->add(std::move(owned));
    }

private slots:
    void init()
    {
        settings = std::make_unique<QSettings>(dir.filePath(QStringLiteral("s.ini")), QSettings::IniFormat);
        settings->clear();
        engine = std::make_unique<FakeEngine>();
        inputs = std::make_unique<InputModel>();
        inputs->setInputs({camera(1), pluginInput(2)});
        onAir.clear();
        live.clear();
        build();
    }

    void startsInactiveAndRemembersActivation()
    {
        QCOMPARE(plugin->activations, 0);
        QVERIFY(registry->inputTypes().isEmpty());
        registry->activate(PluginId);
        QCOMPARE(plugin->activations, 1);
        QCOMPARE(registry->inputTypes().size(), 1);

        build();
        registry->activateSaved();
        QCOMPARE(plugin->activations, 1); // o novo plugin foi ativado sozinho
        QVERIFY(registry->plugins().constFirst().toMap().value(QStringLiteral("active")).toBool());
    }

    // Um plugin com FirstRun::Active vem ativo na primeira vez; depois vale a escolha do operador.
    void firstRunActiveStartsWithoutAChoiceAndAChoiceWins()
    {
        auto first = std::make_unique<FakePlugin>(plugin::ApiVersion, ExternalId);
        FakePlugin *raw = first.get();
        registry->add(std::move(first), {PluginRegistry::Origin::Builtin, {}, PluginRegistry::FirstRun::Active});
        registry->activateSaved();
        QCOMPARE(raw->activations, 1);
        QVERIFY(registry->isActive(ExternalId));
        QCOMPARE(plugin->activations, 0); // o padrão continua começar desligado

        registry->deactivate(ExternalId); // escolha guardada: desligado
        registry->remove(ExternalId);
        auto again = std::make_unique<FakePlugin>(plugin::ApiVersion, ExternalId);
        FakePlugin *second = again.get();
        registry->add(std::move(again), {PluginRegistry::Origin::Builtin, {}, PluginRegistry::FirstRun::Active});
        registry->activateSaved();
        QCOMPARE(second->activations, 0);
        QVERIFY(!registry->isActive(ExternalId));
    }

    void inputTypesCarryDraftControls()
    {
        const QString key = QStringLiteral("draftControlsQml");
        registry->activate(PluginId);
        QVERIFY(registry->inputTypes().constFirst().toMap().value(key).toUrl().isEmpty());

        registry->deactivate(PluginId);
        const QUrl controls(QStringLiteral("qrc:/test/Controls.qml"));
        plugin->draftControls = controls;
        registry->activate(PluginId);
        QCOMPARE(registry->inputTypes().constFirst().toMap().value(key).toUrl(), controls);
    }

    // A busca que as telas do "Adicionar input" usam (formulário e controles da prévia).
    void inputTypeFindsTheActiveType()
    {
        QVERIFY(registry->inputType(PluginId, TypeId).isEmpty()); // inativo
        registry->activate(PluginId);
        const QVariantMap type = registry->inputType(PluginId, TypeId);
        QCOMPARE(type, registry->inputTypes().constFirst().toMap());
        QVERIFY(registry->inputType(PluginId, QStringLiteral("outro")).isEmpty());
        QVERIFY(registry->inputType(QStringLiteral("outro.plugin"), TypeId).isEmpty());
    }

    void otherApiVersionIsNotActivated()
    {
        build(plugin::ApiVersion + 1);
        registry->activate(PluginId);
        QCOMPARE(plugin->activations, 0);
        QVERIFY(!registry->plugins().constFirst().toMap().value(QStringLiteral("problem")).toString().isEmpty());
    }

    void deactivatingRemovesTypesAndActions()
    {
        registry->activate(PluginId);
        registry->deactivate(PluginId);
        QCOMPARE(plugin->deactivations, 1);
        QVERIFY(registry->inputTypes().isEmpty());
        QVERIFY(registry->actionList().isEmpty());
        QVERIFY(!registry->runAction(NextAction, 2));
    }

    void removeStopsTheRunningPluginAndKeepsTheChoice()
    {
        registry->activate(PluginId);
        int deactivations = 0;
        plugin->deactivationsAfterRemoval = &deactivations;
        QSignalSpy changed(registry.get(), &PluginRegistry::changed);
        QVERIFY(registry->remove(PluginId));
        plugin = nullptr; // destruído pelo registro
        QCOMPARE(deactivations, 1);
        QVERIFY(!registry->contains(PluginId));
        QVERIFY(registry->plugins().isEmpty());
        QCOMPARE(changed.count(), 1);
        QVERIFY(!registry->remove(PluginId));

        // A mesma versão (ou outra) entrando de novo volta ativa: a escolha ficou guardada.
        auto again = std::make_unique<FakePlugin>();
        FakePlugin *raw = again.get();
        registry->add(std::move(again), {PluginRegistry::Origin::External, {}});
        registry->activateSaved();
        QCOMPARE(raw->activations, 1);
        QVERIFY(registry->isActive(PluginId));
    }

    void externalOriginIsDescribed()
    {
        registry->add(std::make_unique<FakePlugin>(plugin::ApiVersion, ExternalId),
                      {PluginRegistry::Origin::External, {}});
        QVERIFY(!describedAs(*registry, PluginId).value(QStringLiteral("external")).toBool());
        QVERIFY(describedAs(*registry, ExternalId).value(QStringLiteral("external")).toBool());
        QVERIFY(registry->contains(ExternalId));
    }

    void problemFromTheInstallerBlocksActivation()
    {
        auto external = std::make_unique<FakePlugin>(plugin::ApiVersion, ExternalId);
        FakePlugin *raw = external.get();
        registry->add(std::move(external), {PluginRegistry::Origin::External, QStringLiteral("Sem assinatura")});
        registry->activate(ExternalId);
        QCOMPARE(raw->activations, 0);
        QVERIFY(!registry->isActive(ExternalId));
        QCOMPARE(describedAs(*registry, ExternalId).value(QStringLiteral("problem")).toString(),
                 QStringLiteral("Sem assinatura"));
    }

    void problemStopsThePluginAndClearingItBringsItBack()
    {
        registry->activate(PluginId);
        QSignalSpy changed(registry.get(), &PluginRegistry::changed);
        registry->setProblem(PluginId, QStringLiteral("Arquivos alterados"));
        QCOMPARE(plugin->deactivations, 1);
        QVERIFY(!registry->isActive(PluginId));
        QCOMPARE(changed.count(), 1);
        registry->setProblem(PluginId, QStringLiteral("Arquivos alterados"));
        QCOMPARE(changed.count(), 1); // nada mudou

        registry->setProblem(PluginId, {});
        QCOMPARE(plugin->activations, 2);
        QVERIFY(registry->isActive(PluginId));
    }

    void clearingAProblemDoesNotStartAPluginThatWasOff()
    {
        registry->setProblem(PluginId, QStringLiteral("Arquivos alterados"));
        registry->setProblem(PluginId, {});
        QCOMPARE(plugin->activations, 0);
        QVERIFY(!registry->isActive(PluginId));
    }

    void hostSeesOnlyItsInputsAndScopedSecrets()
    {
        registry->activate(PluginId);
        const QList<plugin::InputRef> refs = plugin->m_host->inputs();
        QCOMPARE(refs.size(), 1);
        QCOMPARE(refs.constFirst().id, 2);
        QCOMPARE(refs.constFirst().state.value(QStringLiteral("x")).toInt(), 1);
        plugin->m_host->writeSecret(QStringLiteral("token"), QStringLiteral("abc"));
        QCOMPARE(secrets.read(QStringLiteral("plugin/test.plugin/token")), QStringLiteral("abc"));
        QVERIFY(plugin->m_host->storagePath().endsWith(QStringLiteral("plugins/test.plugin")));
    }

    // O preview não é "no ar" para a transmissão: inputsLive é só program e overlays.
    void liveInputsLeaveThePreviewOutAndAreOnlyOwn()
    {
        registry->activate(PluginId);
        onAir = {1, 2};
        live = {1};
        QCOMPARE(plugin->m_host->inputsOnAir(), QList<InputId>{2});
        QVERIFY(plugin->m_host->inputsLive().isEmpty()); // o 2 está só no preview; o 1 é câmera
        live = {2, 2};
        QCOMPARE(plugin->m_host->inputsLive(), QList<InputId>{2});
    }

    void frameAndStatusOnlyForOwnInputs()
    {
        registry->activate(PluginId);
        plugin->m_host->setInputFrame(2, QStringLiteral("/tmp/f.png"));
        plugin->m_host->setInputFrame(1, QStringLiteral("/tmp/g.png")); // câmera: não é dele
        QCOMPARE(engine->inputFrames.value(2), QStringLiteral("/tmp/f.png"));
        QVERIFY(!engine->inputFrames.contains(1));
        plugin->m_host->setInputStatus(2, QStringLiteral("2/6"));
        QCOMPARE(inputs->get(2).value(QStringLiteral("pluginStatus")).toString(), QStringLiteral("2/6"));
    }

    void stateGoesToThePresetWithoutRecreatingTheSource()
    {
        registry->activate(PluginId);
        plugin->m_host->setInputState(2, {{QStringLiteral("x"), 7}});
        QCOMPARE(PluginInput::stateOf(*inputs->find(2)).value(QStringLiteral("x")).toInt(), 7);
        QVERIFY(engine->updatedInputs.isEmpty());
    }

    void pluginIsToldWhenInputsChange()
    {
        registry->activate(PluginId);
        const int before = plugin->inputsChangedCalls;
        inputs->append(pluginInput(3));
        inputs->append(pluginInput(4)); // agrupado: um aviso só
        QTRY_COMPARE(plugin->inputsChangedCalls, before + 1);
    }

    // A resolução do projeto chega ao plugin (frameSize) e só avisa quando muda de fato.
    void pluginDrawsAtTheProjectResolution()
    {
        registry->activate(PluginId);
        QCOMPARE(plugin->m_host->frameSize(), QSize(1920, 1080));
        registry->setFrameSize({1280, 720});
        registry->setFrameSize({1280, 720});
        QCOMPARE(plugin->sizesSeen, QList<QSize>{QSize(1280, 720)});
        QCOMPARE(plugin->m_host->frameSize(), QSize(1280, 720));
        registry->setFrameSize({}); // vazio não vale
        QCOMPARE(plugin->m_host->frameSize(), QSize(1280, 720));
    }

    void stepRunsTheTypeActionOnTheInputOnAir()
    {
        registry->activate(PluginId);
        QVERIFY(!registry->step(1, +1)); // câmera no program: não é de plugin
        onAir = {2};
        QVERIFY(registry->step(NoInput, +1));
        QCOMPARE(plugin->ran.constLast(), qMakePair(NextAction, InputId(2)));
        QVERIFY(!registry->step(NoInput, -1)); // o tipo não declarou "anterior"
        QVERIFY(!registry->first(NoInput));    // nem "primeira"
    }

    void actionOnAnotherPluginsInputIsRefused()
    {
        registry->activate(PluginId);
        QVERIFY(!registry->runAction(NextAction, 1));
        QVERIFY(registry->run(NextAction, 2));
        QCOMPARE(registry->actionLabel(NextAction), QStringLiteral("Teste › Próxima"));
    }

    void inputInfoListsCardActions()
    {
        registry->activate(PluginId);
        const QVariantMap info = registry->inputInfo(2);
        QVERIFY(info.value(QStringLiteral("active")).toBool());
        QCOMPARE(info.value(QStringLiteral("cardActions")).toList().size(), 1);
        registry->deactivate(PluginId);
        QVERIFY(!registry->inputInfo(2).value(QStringLiteral("active")).toBool());
    }

    void rundownCuesComeFromTheInputPlugin()
    {
        registry->activate(PluginId);
        QCOMPARE(registry->inputInfo(2).value(QStringLiteral("rundownCues")).toString(), CuesQuery);
        PluginRundownCues cues(registry.get());
        const QList<RundownCue> offers = cues.offers(2);
        QCOMPARE(offers.size(), 1); // sem ação registrada ou sem rótulo: fora
        QCOMPARE(offers.constFirst().key, QStringLiteral("hymn:15"));
        QCOMPARE(offers.constFirst().label, QStringLiteral("Hino 15"));
        QCOMPARE(offers.constFirst().action, CueAction);
        QCOMPARE(offers.constFirst().params.value(QStringLiteral("hymn")).toInt(), 15);
        QCOMPARE(plugin->queriedInputs, QList<InputId>{2});

        QVERIFY(cues.offers(1).isEmpty()); // câmera: nenhuma consulta
        QCOMPARE(plugin->queriedInputs.size(), 1);

        QVERIFY(cues.run(2, offers.constFirst()));
        QCOMPARE(plugin->ran.constLast(), qMakePair(CueAction, InputId(2)));
        QCOMPARE(plugin->ranWith.constLast().value(QStringLiteral("hymn")).toInt(), 15);

        registry->deactivate(PluginId);
        QVERIFY(cues.offers(2).isEmpty());
        QVERIFY(!cues.run(2, offers.constFirst()));
    }

    void cueForInputOfAnotherPluginIsRefused()
    {
        auto other = std::make_unique<FakePlugin>(plugin::ApiVersion, QStringLiteral("test.other"));
        FakePlugin *otherPlugin = other.get();
        registry->add(std::move(other));
        Input foreign = pluginInput(3);
        foreign.settings = PluginInput::settingsFor(QStringLiteral("test.other"), TypeId, {});
        inputs->setInputs({camera(1), pluginInput(2), foreign});
        registry->activate(PluginId);
        registry->activate(QStringLiteral("test.other"));

        PluginRundownCues cues(registry.get());
        const RundownCue cue{CueAction, {{QStringLiteral("hymn"), 15}}, QStringLiteral("hymn:15"), QStringLiteral("Hino 15")};
        QVERIFY(!cues.run(3, cue)); // a ação é do primeiro plugin; o input, do outro
        QVERIFY(!cues.run(1, cue)); // câmera
        QVERIFY(plugin->ran.isEmpty());
        QVERIFY(otherPlugin->ran.isEmpty());
    }

    void newDraftIsAValidPluginInput()
    {
        registry->activate(PluginId);
        const QVariantMap draft = registry->newDraft(PluginId, TypeId);
        QCOMPARE(draft.value(QStringLiteral("name")).toString(), QStringLiteral("Coisa 2"));
        const Input input = InputDraft::toInput(draft, 9);
        QCOMPARE(input.kind, InputKind::Plugin);
        QVERIFY(InputDraft::validate(input).isEmpty());
        QCOMPARE(input.detail, QStringLiteral("Coisa · Teste"));
    }

    void pluginInputWithoutTypeIsInvalid()
    {
        Input input = pluginInput(5);
        input.settings.remove(QStringLiteral("type"));
        QVERIFY(!InputDraft::validate(input).isEmpty());
    }

    // Plugin ausente: o input volta igual ao salvar o preset.
    void presetKeepsPluginInputsAsTheyAre()
    {
        Project project;
        project.inputs = {pluginInput(2)};
        project.inputs[0].detail = QStringLiteral("Coisa · Teste");
        Project reopened;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(ProjectSerializer::toJson(project), &reopened, &error));
        QCOMPARE(reopened.inputs.size(), 1);
        QCOMPARE(reopened.inputs.constFirst().kind, InputKind::Plugin);
        QCOMPARE(reopened.inputs.constFirst().settings, project.inputs.constFirst().settings);
    }

    void pluginShortcutsAndTriggersSurviveTheRoundTrip()
    {
        Shortcut shortcut;
        shortcut.id = QStringLiteral("s");
        shortcut.keys = QStringLiteral("H");
        shortcut.action = Shortcut::Action::PluginAction;
        shortcut.pluginAction = NextAction;
        const QList<Shortcut> back = Shortcut::fromList(Shortcut::toList({shortcut}), true);
        QCOMPARE(back.size(), 1);
        QCOMPARE(back.constFirst().pluginAction, NextAction);
        QCOMPARE(Shortcut::actionKey(shortcut), QStringLiteral("plugin:test.next"));

        Trigger trigger{Trigger::When::OnAir, Trigger::Action::PluginAction, 0, 2, NextAction, {}};
        QCOMPARE(Trigger::fromList(Trigger::toList({trigger})), QList<Trigger>{trigger});
        trigger.pluginAction.clear();
        QVERIFY(Trigger::fromList(Trigger::toList({trigger})).isEmpty());
    }
};

QTEST_MAIN(TestPluginRegistry)
#include "tst_pluginregistry.moc"
