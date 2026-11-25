#include "DraftPreview.h"
#include "DraftPreviewController.h"
#include "Engine.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "InputSignal.h"
#include "MemorySecretStore.h"
#include "PluginInput.h"
#include "PluginRegistry.h"

#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

namespace {

const QString PluginId = QStringLiteral("test.drafts");
const QString OtherId = QStringLiteral("test.other");
const QString DrawnType = QStringLiteral("drawn");
const QString PlainType = QStringLiteral("plain"); // tipo sem prévia (InputType::draftPreview false)

// Plugin que desenha a prévia do tipo DrawnType: responde na hora (`answer`) ou depois (frame()).
class DraftPlugin final : public plugin::FourclipPlugin
{
public:
    explicit DraftPlugin(QString id)
        : m_id(std::move(id))
    {
    }

    plugin::Manifest manifest() const override
    {
        plugin::Manifest manifest;
        manifest.id = m_id;
        manifest.name = QStringLiteral("Teste");
        manifest.version = QStringLiteral("1.0");
        return manifest;
    }

    void activate(plugin::PluginHost &host) override
    {
        m_host = &host;
        plugin::InputType drawn;
        drawn.typeId = DrawnType;
        drawn.name = QStringLiteral("Desenhado");
        drawn.draftPreview = true;
        host.registerInputType(drawn);
        plugin::InputType plain;
        plain.typeId = PlainType;
        plain.name = QStringLiteral("Simples");
        host.registerInputType(plain);
    }

    void deactivate() override { m_host = nullptr; }
    bool runAction(const QString &, InputId) override { return false; }

    bool showDraft(const plugin::Draft &draft) override
    {
        requests.append(draft);
        if (!answer.isNull())
            m_host->setDraftFrame(draft.id, answer);
        return accepts;
    }

    void clearDraft() override { ++clears; }

    void frame(const QString &file) { m_host->setDraftFrame(requests.last().id, file); }

    plugin::PluginHost *m_host = nullptr;
    QString m_id;
    QString answer;       // nulo: não responde dentro de showDraft
    bool accepts = true;
    QList<plugin::Draft> requests;
    int clears = 0;
};

QVariantMap pluginDraft(const QString &pluginId, const QString &typeId, const QVariantMap &state = {})
{
    return {{QStringLiteral("kind"), int(InputKind::Plugin)},
            {QStringLiteral("name"), QStringLiteral("Novo")},
            {QStringLiteral("settings"), PluginInput::settingsFor(pluginId, typeId, state)}};
}

} // namespace

// Prévia dos rascunhos de plugin no "Adicionar input": o plugin desenha, o motor mostra como
// imagem, nada entra no projeto, e plugin sem prévia vira aviso.
class TestPluginDrafts : public QObject
{
    Q_OBJECT

private:
    static constexpr int DebounceMs = 20;

    QTemporaryDir m_dir;
    std::unique_ptr<QSettings> m_settings;
    FakeEngine m_engine;
    InputModel m_inputs;
    MemorySecretStore m_secrets;
    std::unique_ptr<PluginRegistry> m_registry; // vive mais que o controlador (como no App)
    std::unique_ptr<DraftPreviewController> m_preview;
    DraftPlugin *m_plugin = nullptr;
    DraftPlugin *m_other = nullptr;

    void build()
    {
        m_preview.reset();
        m_registry.reset();
        PluginContext::Services services;
        services.inputs = &m_inputs;
        services.engine = &m_engine;
        services.secrets = &m_secrets;
        services.storageRoot = m_dir.filePath(QStringLiteral("plugins"));
        m_registry = std::make_unique<PluginRegistry>(m_settings.get(), services);
        auto plugin = std::make_unique<DraftPlugin>(PluginId);
        auto other = std::make_unique<DraftPlugin>(OtherId);
        m_plugin = plugin.get();
        m_other = other.get();
        m_registry->add(std::move(plugin));
        m_registry->add(std::move(other));
        m_registry->activate(PluginId);
        m_registry->activate(OtherId);
        m_preview = std::make_unique<DraftPreviewController>(&m_engine, &m_inputs, nullptr, DebounceMs);
        m_preview->setPluginDrafts(m_registry->drafts());
    }

private slots:
    void init()
    {
        m_settings = std::make_unique<QSettings>(m_dir.filePath(QStringLiteral("s.ini")), QSettings::IniFormat);
        m_settings->clear();
        m_engine.draftPreviews.clear();
        m_engine.draftClears = 0;
        m_engine.draftPreview = true;
        build();
    }

    void cleanup()
    {
        m_preview.reset();
        m_registry.reset();
    }

    void frameFromThePluginIsShownAsAnImage()
    {
        m_plugin->answer = QStringLiteral("quadro-1.png");
        m_preview->show(pluginDraft(PluginId, DrawnType, {{QStringLiteral("x"), 1}}));
        QCOMPARE(m_preview->status(), DraftPreviewController::Pending);
        QVERIFY(m_plugin->requests.isEmpty()); // espera o debounce, como as outras fontes

        QTRY_COMPARE(m_preview->status(), DraftPreviewController::Showing);
        QCOMPARE(m_plugin->requests.size(), 1);
        QCOMPARE(m_plugin->requests.first().typeId, DrawnType);
        QCOMPARE(m_plugin->requests.first().state.value(QStringLiteral("x")).toInt(), 1);
        QCOMPARE(m_engine.draftPreviews.size(), 1);
        const Input shown = m_engine.draftPreviews.first();
        QCOMPARE(shown.kind, InputKind::Image);
        QCOMPARE(shown.settings.value(QStringLiteral("file")).toString(), m_plugin->answer);
        QVERIFY(shown.muted);
        QVERIFY(m_inputs.inputs().isEmpty()); // nenhum input criado
        QCOMPARE(m_preview->feed(), DraftPreviewController::GeneratedFeed);
    }

    void laterFramesReplaceTheImageAndEmptyMeansNothingYet()
    {
        m_preview->show(pluginDraft(PluginId, DrawnType));
        QTRY_COMPARE(m_plugin->requests.size(), 1);
        QCOMPARE(m_preview->status(), DraftPreviewController::Pending); // até o primeiro quadro
        QVERIFY(m_engine.draftPreviews.isEmpty());

        m_plugin->frame(QStringLiteral("a.png"));
        QCOMPARE(m_preview->status(), DraftPreviewController::Showing);
        m_plugin->frame(QStringLiteral("b.png")); // o que ele mostraria mudou
        QCOMPARE(m_engine.draftPreviews.size(), 2);
        QCOMPARE(m_engine.draftPreviews.last().settings.value(QStringLiteral("file")).toString(),
                 QStringLiteral("b.png"));

        const int clears = m_engine.draftClears;
        m_plugin->frame(QString());
        QCOMPARE(m_preview->status(), DraftPreviewController::Empty);
        QCOMPARE(m_engine.draftClears, clears + 1);
    }

    void typeWithoutPreviewShowsThePlaceholder()
    {
        m_preview->show(pluginDraft(PluginId, PlainType));
        QCOMPARE(m_preview->status(), DraftPreviewController::Unsupported);
        QTest::qWait(DebounceMs * 4);
        QVERIFY(m_plugin->requests.isEmpty());
        QVERIFY(m_engine.draftPreviews.isEmpty());
    }

    void inactivePluginOrNoRegistryShowsThePlaceholder()
    {
        m_registry->deactivate(PluginId);
        m_preview->show(pluginDraft(PluginId, DrawnType));
        QCOMPARE(m_preview->status(), DraftPreviewController::Unsupported);

        DraftPreviewController alone(&m_engine, &m_inputs, nullptr, DebounceMs);
        alone.show(pluginDraft(OtherId, DrawnType));
        QCOMPARE(alone.status(), DraftPreviewController::Unsupported);
    }

    void pluginThatRefusesShowsThePlaceholder()
    {
        m_plugin->accepts = false;
        m_preview->show(pluginDraft(PluginId, DrawnType));
        QTRY_COMPARE(m_preview->status(), DraftPreviewController::Unsupported);
        QCOMPARE(m_plugin->requests.size(), 1);
        QVERIFY(m_engine.draftPreviews.isEmpty());
    }

    void changedStateCancelsAndAsksAgain()
    {
        m_plugin->answer = QStringLiteral("a.png");
        m_preview->show(pluginDraft(PluginId, DrawnType, {{QStringLiteral("x"), 1}}));
        QTRY_COMPARE(m_preview->status(), DraftPreviewController::Showing);

        m_preview->show(pluginDraft(PluginId, DrawnType, {{QStringLiteral("x"), 2}}));
        QCOMPARE(m_plugin->clears, 1);
        QCOMPARE(m_preview->status(), DraftPreviewController::Pending);
        QTRY_COMPARE(m_plugin->requests.size(), 2);
        QCOMPARE(m_plugin->requests.last().state.value(QStringLiteral("x")).toInt(), 2);
        QVERIFY(m_plugin->requests.last().id != m_plugin->requests.first().id);
    }

    void frameOfAnOldDraftOrOtherPluginIsIgnored()
    {
        m_preview->show(pluginDraft(PluginId, DrawnType, {{QStringLiteral("x"), 1}}));
        QTRY_COMPARE(m_plugin->requests.size(), 1);
        const int oldId = m_plugin->requests.last().id;
        m_preview->show(pluginDraft(PluginId, DrawnType, {{QStringLiteral("x"), 2}}));
        QTRY_COMPARE(m_plugin->requests.size(), 2);

        m_plugin->m_host->setDraftFrame(oldId, QStringLiteral("velho.png"));
        m_other->m_host->setDraftFrame(m_plugin->requests.last().id, QStringLiteral("outro.png"));
        QVERIFY(m_engine.draftPreviews.isEmpty());
        QCOMPARE(m_preview->status(), DraftPreviewController::Pending);
    }

    void clearStopsThePluginAndLateFramesAreIgnored()
    {
        m_plugin->answer = QStringLiteral("a.png");
        m_preview->show(pluginDraft(PluginId, DrawnType));
        QTRY_COMPARE(m_preview->status(), DraftPreviewController::Showing);
        const int engineClears = m_engine.draftClears;

        m_preview->clear();
        QCOMPARE(m_plugin->clears, 1);
        QCOMPARE(m_engine.draftClears, engineClears + 1);
        m_plugin->frame(QStringLiteral("tarde.png"));
        QCOMPARE(m_engine.draftPreviews.size(), 1);
        QCOMPARE(m_preview->status(), DraftPreviewController::Empty);
    }

    void switchingToAnotherKindStopsThePlugin()
    {
        m_plugin->answer = QStringLiteral("a.png");
        m_preview->show(pluginDraft(PluginId, DrawnType));
        QTRY_COMPARE(m_preview->status(), DraftPreviewController::Showing);
        m_preview->show({{QStringLiteral("kind"), int(InputKind::Title)}, {QStringLiteral("slideText"), QStringLiteral("Avisos")}});
        QCOMPARE(m_plugin->clears, 1);
        QTRY_COMPARE(m_engine.draftPreviews.last().kind, InputKind::Title);
    }

    // O plugin saiu com o diálogo aberto: o aviso de "sem prévia", não o de "nada a mostrar".
    void deactivatingThePluginShowsThePlaceholder()
    {
        m_plugin->answer = QStringLiteral("a.png");
        m_preview->show(pluginDraft(PluginId, DrawnType));
        QTRY_COMPARE(m_preview->status(), DraftPreviewController::Showing);
        const int engineClears = m_engine.draftClears;
        m_registry->deactivate(PluginId);
        QCOMPARE(m_plugin->clears, 1);
        QCOMPARE(m_preview->status(), DraftPreviewController::Unsupported);
        QCOMPARE(m_engine.draftClears, engineClears + 1);
        QTest::qWait(DebounceMs * 4);
        QCOMPARE(m_plugin->requests.size(), 1); // não pede a um plugin desativado

        // Reativado, a próxima mudança do formulário volta a pedir o quadro.
        m_registry->activate(PluginId);
        m_preview->show(pluginDraft(PluginId, DrawnType));
        QTRY_COMPARE(m_preview->status(), DraftPreviewController::Showing);
        QCOMPARE(m_plugin->requests.size(), 2);
    }

    // Digitar o nome (ou trocar o grupo) não cancela o pedido que o plugin acompanha.
    void typingTheNameKeepsFollowingThePlugin()
    {
        m_preview->show(pluginDraft(PluginId, DrawnType));
        QTRY_COMPARE(m_plugin->requests.size(), 1);
        m_plugin->frame(QString()); // nada a mostrar ainda
        QCOMPARE(m_preview->status(), DraftPreviewController::Empty);

        QVariantMap renamed = pluginDraft(PluginId, DrawnType);
        renamed.insert(QStringLiteral("name"), QStringLiteral("Hinos da noite"));
        m_preview->show(renamed);
        QCOMPARE(m_preview->status(), DraftPreviewController::Empty);
        QTest::qWait(DebounceMs * 4);
        QCOMPARE(m_plugin->requests.size(), 1);
        QCOMPARE(m_plugin->clears, 0);

        m_plugin->frame(QStringLiteral("a.png")); // o plugin continua mandando quadros
        QCOMPARE(m_preview->status(), DraftPreviewController::Showing);
        m_preview->show(pluginDraft(PluginId, DrawnType));
        QCOMPARE(m_preview->status(), DraftPreviewController::Showing);
        QTest::qWait(DebounceMs * 4);
        QCOMPARE(m_plugin->requests.size(), 1);
    }

    // Stream na prévia (com sinal) → Hinário: a fonte do stream sai e o sinal dela não fica.
    void streamThenPluginDropsTheStreamAndItsSignal()
    {
        m_preview->show({{QStringLiteral("kind"), int(InputKind::Stream)},
                         {QStringLiteral("settings"), QVariantMap{{QStringLiteral("url"), QStringLiteral("rtmp://127.0.0.1/live/x")}}}});
        QTRY_COMPARE(m_preview->status(), DraftPreviewController::Showing);
        emit m_engine.inputSignalChanged(DraftThumbnailKey, InputSignal::Live);
        QCOMPARE(m_preview->signalState(), int(InputSignal::Live));
        const int engineClears = m_engine.draftClears;

        m_preview->show(pluginDraft(PluginId, DrawnType));
        QTRY_COMPARE(m_plugin->requests.size(), 1);
        QCOMPARE(m_engine.draftClears, engineClears + 1); // o stream não espera o plugin
        QCOMPARE(m_preview->signalState(), int(InputSignal::None));
        emit m_engine.inputSignalChanged(DraftThumbnailKey, InputSignal::Lost); // aviso atrasado
        QCOMPARE(m_preview->signalState(), int(InputSignal::None));

        m_plugin->frame(QStringLiteral("a.png"));
        QCOMPARE(m_preview->status(), DraftPreviewController::Showing);
        QCOMPARE(m_preview->signalState(), int(InputSignal::None));
        m_plugin->frame(QString());
        QCOMPARE(m_preview->signalState(), int(InputSignal::None));
    }

    void returningToTheShownDraftFollowsThePluginAgain()
    {
        m_plugin->answer = QStringLiteral("a.png");
        m_preview->show(pluginDraft(PluginId, DrawnType, {{QStringLiteral("x"), 1}}));
        QTRY_COMPARE(m_preview->status(), DraftPreviewController::Showing);
        m_preview->show(pluginDraft(PluginId, DrawnType, {{QStringLiteral("x"), 2}}));
        m_preview->show(pluginDraft(PluginId, DrawnType, {{QStringLiteral("x"), 1}})); // antes do debounce
        QCOMPARE(m_preview->status(), DraftPreviewController::Showing);
        QCOMPARE(m_plugin->requests.size(), 2); // pediu de novo o mesmo rascunho
        QCOMPARE(m_plugin->requests.last().state.value(QStringLiteral("x")).toInt(), 1);
    }

    // O quadro do plugin ocupa a prévia inteira, como no input de verdade (LayerFit::Fill): sem a
    // margem de segurança do "contain", que deixava a prévia menor e com borda preta.
    void frameSourceFillsTheWholeFrame()
    {
        const Input source = DraftPreview::frameSource(QStringLiteral("q.png"));
        QCOMPARE(source.kind, InputKind::Image);
        QCOMPARE(source.settings.value(QStringLiteral("fit")).toString(), QStringLiteral("fill"));
        QVERIFY(source.muted);
    }

    // Fechar o 4clip com o diálogo aberto: o App solta o registro antes de apagar os filhos, o
    // plugin recebe clearDraft uma vez e o registro pode sair antes do controlador.
    void releasingTheRegistryEndsTheOpenRequestOnce()
    {
        m_plugin->answer = QStringLiteral("a.png");
        m_preview->show(pluginDraft(PluginId, DrawnType));
        QTRY_COMPARE(m_preview->status(), DraftPreviewController::Showing);

        m_preview->setPluginDrafts(nullptr);
        QCOMPARE(m_plugin->clears, 1);
        m_preview->setPluginDrafts(nullptr);
        QCOMPARE(m_plugin->clears, 1);
        m_registry.reset(); // antes do controlador
        m_plugin = nullptr;
        m_other = nullptr;
        m_preview.reset(); // não toca o registro apagado
    }

    // Plugin retirado (desinstalado) com o diálogo aberto: o aviso de "sem prévia".
    void removingThePluginWithAnOpenRequestShowsThePlaceholder()
    {
        m_plugin->answer = QStringLiteral("a.png");
        m_preview->show(pluginDraft(PluginId, DrawnType));
        QTRY_COMPARE(m_preview->status(), DraftPreviewController::Showing);

        QVERIFY(m_registry->remove(PluginId));
        m_plugin = nullptr;
        QCOMPARE(m_preview->status(), DraftPreviewController::Unsupported);
        QTest::qWait(DebounceMs * 4);
        QCOMPARE(m_preview->status(), DraftPreviewController::Unsupported);
    }
};

QTEST_MAIN(TestPluginDrafts)
#include "tst_plugindrafts.moc"
