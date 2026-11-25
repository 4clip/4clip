#include "Ed25519Verifier.h"
#include "InstalledPluginsFixture.h"
#include "PluginPackage.h"
#include "PluginPermissions.h"

#include <QDir>
#include <QFileInfo>
#include <QSignalSpy>

using namespace plugintest;
using namespace fourclip::plugin::packages;

namespace {

// Plugin do próprio 4clip com o mesmo id do exemplo.
class Builtin final : public fourclip::plugin::FourclipPlugin
{
public:
    fourclip::plugin::Manifest manifest() const override
    {
        fourclip::plugin::Manifest manifest;
        manifest.id = ExemploId;
        manifest.name = QStringLiteral("Interno");
        return manifest;
    }
    void activate(fourclip::plugin::PluginHost &) override {}
    void deactivate() override {}
    bool runAction(const QString &, fourclip::InputId) override { return false; }
};

} // namespace

// Plugins instalados (App.externalPlugins): pacote do exemplo montado pelo build, instalar de
// arquivo com e sem assinatura, processo do exemplo ativo no registro, desinstalar, versão nova
// que espera o plugin sair do ar, voltar versão e reabrir o 4clip com os instalados.
class TestExternalPlugins : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<Fixture> f;

    QString signedPackage(const QString &version)
    {
        return f->writePackage(QStringLiteral("exemplo-%1.fourclipplugin").arg(version), exemploPackage(version, f->key));
    }

    void installSigned(const QString &version)
    {
        QVERIFY(f->installFile(QUrl::fromLocalFile(signedPackage(version))));
    }

private slots:
    void init() { f = std::make_unique<Fixture>(); }
    void cleanup() { f.reset(); }

    void exemploPackageFromTheBuildOpens()
    {
        const TrustedKeys keys;
        const Ed25519Verifier verifier(keys);
        const PluginPackage package = PluginPackage::open(QStringLiteral(FOURCLIP_EXEMPLO_PACKAGE), verifier);
        QVERIFY2(package.isValid(), qPrintable(package.errorString()));
        QCOMPARE(package.manifest().id, ExemploId);
        QVERIFY(!package.signature().isSigned());
        QVERIFY(!package.manifest().executableFor(PluginPlatform::current()).isEmpty());
        QCOMPARE(package.manifest().actions.size(), 2);
        QCOMPARE(package.manifest().inputTypes.constFirst().typeId, ExemploType);
    }

    void permissionsInPlainLanguage()
    {
        QCOMPARE(PluginPermissions::describe(QStringLiteral("network:meuhinario.com.br")),
                 QStringLiteral("Internet: só meuhinario.com.br"));
        QVERIFY(PluginPermissions::describe(QStringLiteral("secrets")) != QStringLiteral("secrets"));
        QVERIFY(PluginPermissions::describe(QStringLiteral("storage")) != QStringLiteral("storage"));
        QVERIFY(PluginPermissions::describe(QStringLiteral("localServer")) != QStringLiteral("localServer"));
        QCOMPARE(PluginPermissions::describe(QStringLiteral("camera")), QStringLiteral("camera"));
        QCOMPARE(PluginPermissions::describe(QStringLiteral("network:")), QStringLiteral("network:"));
    }

    void previewShowsSignatureAndPermissions()
    {
        const QVariantMap preview = f->controller->inspectFile(QUrl::fromLocalFile(signedPackage(QStringLiteral("1.0.0"))));
        QVERIFY(preview.value(QStringLiteral("canInstall")).toBool());
        QCOMPARE(preview.value(QStringLiteral("signature")).toString(), QStringLiteral("signed"));
        QCOMPARE(preview.value(QStringLiteral("keyId")).toString(), f->key.id);
        QCOMPARE(preview.value(QStringLiteral("digest")).toString().size(), 64);
        const QVariantMap permission = preview.value(QStringLiteral("permissions")).toList().constFirst().toMap();
        QCOMPARE(permission.value(QStringLiteral("permission")).toString(), QStringLiteral("storage"));
        QCOMPARE(permission.value(QStringLiteral("text")).toString(), PluginPermissions::describe(QStringLiteral("storage")));
        QVERIFY(!preview.value(QStringLiteral("update")).toBool());
    }

    void signedPackageInstallsAndTheProcessRuns()
    {
        QSignalSpy installed(f->controller.get(), &ExternalPluginsController::installed);
        installSigned(QStringLiteral("1.0.0"));
        QCOMPARE(installed.count(), 1);
        QVERIFY(f->registry->contains(ExemploId));
        QVERIFY(f->registry->isActive(ExemploId));
        const QVariantMap described = f->described(ExemploId);
        QVERIFY(described.value(QStringLiteral("signed")).toBool());
        QVERIFY(described.value(QStringLiteral("problem")).toString().isEmpty());
        QTRY_COMPARE_WITH_TIMEOUT(f->stateOf(ExemploId), QStringLiteral("running"), WaitMs);
        // O processo registrou a ação declarada no pacote (sem registro, actionLabel devolve o id).
        QTRY_VERIFY_WITH_TIMEOUT(f->registry->actionLabel(CountAction) != CountAction, WaitMs);
        QVERIFY(f->registry->run(CountAction, 1));
    }

    // Instalado de pacote: a página de configuração do QML do pacote e o controlador (réplica)
    // chegam ao registro como os de um plugin interno; com o motor que desenha páginas, o input
    // recebe a página do servidor local do processo; e a seta → (próxima) vai ao plugin.
    void installedPluginBringsScreensControllerAndPage()
    {
        f->engine.webPagesSupported = true;
        installSigned(QStringLiteral("1.0.0"));
        QTRY_VERIFY_WITH_TIMEOUT(f->registry->controller(ExemploId) != nullptr, WaitMs);
        QUrl settingsPage;
        for (const QVariant &item : f->registry->plugins()) {
            if (item.toMap().value(QStringLiteral("id")).toString() == ExemploId)
                settingsPage = item.toMap().value(QStringLiteral("settingsPage")).toUrl();
        }
        QVERIFY(settingsPage.isLocalFile());
        QVERIFY(settingsPage.toLocalFile().startsWith(QFileInfo(f->root()).canonicalFilePath()));
        QVERIFY(settingsPage.toLocalFile().endsWith(QStringLiteral("/qml/ContadorConfig.qml")));
        QTRY_VERIFY_WITH_TIMEOUT(f->engine.webPages.contains(1), WaitMs);
        const QUrl page(f->engine.webPages.value(1).url);
        QCOMPARE(page.host(), QStringLiteral("127.0.0.1"));
        QVERIFY(page.port() > 0);
        QVERIFY(f->registry->step(1, +1));
        QTRY_COMPARE_WITH_TIMEOUT(f->registry->controller(ExemploId)->property("count").toInt(), 1, WaitMs);
    }

    void unsignedPackageIsRefusedWithoutTheDeveloperOption()
    {
        QSignalSpy failed(f->controller.get(), &ExternalPluginsController::failed);
        const QUrl file = QUrl::fromLocalFile(QStringLiteral(FOURCLIP_EXEMPLO_PACKAGE));
        const QVariantMap preview = f->controller->inspectFile(file);
        QVERIFY(!preview.value(QStringLiteral("canInstall")).toBool());
        QCOMPARE(preview.value(QStringLiteral("signature")).toString(), QStringLiteral("unsigned"));
        QVERIFY(!f->installFile(file));
        QCOMPARE(failed.count(), 1);
        QVERIFY(!f->registry->contains(ExemploId));
        QVERIFY(!QDir(f->root()).exists(ExemploId));
    }

    void unsignedPackageRunsOnlyWithTheDeveloperOption()
    {
        f->controller->setAllowUnsigned(true);
        QVERIFY(f->installFile(QUrl::fromLocalFile(QStringLiteral(FOURCLIP_EXEMPLO_PACKAGE))));
        QVERIFY(f->registry->isActive(ExemploId));
        QVERIFY(!f->described(ExemploId).value(QStringLiteral("signed")).toBool());

        // Desligar a opção para o plugin na hora; religar traz de volta.
        QSignalSpy changed(f->controller.get(), &ExternalPluginsController::allowUnsignedChanged);
        f->controller->setAllowUnsigned(false);
        QCOMPARE(changed.count(), 1);
        QVERIFY(!f->registry->isActive(ExemploId));
        QVERIFY(!f->described(ExemploId).value(QStringLiteral("problem")).toString().isEmpty());
        f->controller->setAllowUnsigned(true);
        QVERIFY(f->registry->isActive(ExemploId));

        // A escolha fica guardada.
        f->rebuild();
        QVERIFY(f->controller->allowUnsigned());
    }

    void invalidSignatureNeverInstalls()
    {
        const TestKey stranger = TestKey::generate(QStringLiteral("outra"));
        f->controller->setAllowUnsigned(true);
        const QString path = f->writePackage(QStringLiteral("estranho.fourclipplugin"),
                                             exemploPackage(QStringLiteral("1.0.0"), stranger));
        const QVariantMap preview = f->controller->inspectFile(QUrl::fromLocalFile(path));
        QCOMPARE(preview.value(QStringLiteral("signature")).toString(), QStringLiteral("invalid"));
        QVERIFY(!preview.value(QStringLiteral("canInstall")).toBool());
        // A recusa é a frase da assinatura, sem repetir "não confere" na frente.
        QCOMPARE(preview.value(QStringLiteral("refusal")).toString(),
                 preview.value(QStringLiteral("signatureReason")).toString());
        QVERIFY(!f->installFile(QUrl::fromLocalFile(path)));
        QVERIFY(!f->registry->contains(ExemploId));
    }

    void sameVersionTwiceIsRefused()
    {
        installSigned(QStringLiteral("1.0.0"));
        QSignalSpy failed(f->controller.get(), &ExternalPluginsController::failed);
        QVERIFY(!f->installFile(QUrl::fromLocalFile(signedPackage(QStringLiteral("1.0.0")))));
        QCOMPARE(failed.count(), 1);
    }

    // O processo muda de estado (desligar, ligar, rodar): o cartão é o mesmo, só os papéis mudam.
    void modelChangesOnlyTheRolesThatChanged()
    {
        installSigned(QStringLiteral("1.0.0"));
        ExternalPluginModel *model = f->controller->model();
        QCOMPARE(model->count(), 1);
        QTRY_COMPARE_WITH_TIMEOUT(model->data(model->index(0), ExternalPluginModel::ProcessStateRole).toString(),
                                  QStringLiteral("running"), WaitMs);
        QSignalSpy reset(model, &QAbstractItemModel::modelReset);
        QSignalSpy removed(model, &QAbstractItemModel::rowsRemoved);
        QSignalSpy changed(model, &QAbstractItemModel::dataChanged);
        f->registry->deactivate(ExemploId);
        f->registry->activate(ExemploId);
        QTRY_COMPARE_WITH_TIMEOUT(model->data(model->index(0), ExternalPluginModel::ProcessStateRole).toString(),
                                  QStringLiteral("running"), WaitMs);
        QCOMPARE(reset.count(), 0);
        QCOMPARE(removed.count(), 0);
        QVERIFY(changed.count() > 0);
        const auto roles = changed.constFirst().at(2).value<QList<int>>();
        QVERIFY(!roles.contains(ExternalPluginModel::NameRole));

        QVERIFY(f->controller->uninstall(ExemploId));
        QCOMPARE(model->count(), 0);
    }

    void uninstallRemovesFromTheRegistryAndTheDisk()
    {
        installSigned(QStringLiteral("1.0.0"));
        QVERIFY(f->controller->uninstall(ExemploId));
        QVERIFY(!f->registry->contains(ExemploId));
        QVERIFY(f->controller->plugins().isEmpty());
        QVERIFY(!QDir(f->root()).exists(ExemploId));
        QVERIFY(!f->controller->uninstall(ExemploId));
    }

    void uninstallWaitsForTheInputsToLeaveTheAir()
    {
        installSigned(QStringLiteral("1.0.0"));
        f->onAir = {1};
        QSignalSpy failed(f->controller.get(), &ExternalPluginsController::failed);
        QVERIFY(!f->controller->uninstall(ExemploId));
        QCOMPARE(failed.count(), 1);
        QVERIFY(f->registry->contains(ExemploId));
    }

    void updateWaitsUntilThePluginLeavesTheAir()
    {
        installSigned(QStringLiteral("1.0.0"));
        f->onAir = {1};
        installSigned(QStringLiteral("1.1.0"));
        QCOMPARE(f->controller->installedVersion(ExemploId), QStringLiteral("1.0.0"));
        QCOMPARE(f->described(ExemploId).value(QStringLiteral("pendingVersion")).toString(), QStringLiteral("1.1.0"));

        f->controller->applyPendingVersions(); // ainda no ar
        QCOMPARE(f->controller->installedVersion(ExemploId), QStringLiteral("1.0.0"));

        f->onAir.clear();
        f->controller->applyPendingVersions();
        QCOMPARE(f->controller->installedVersion(ExemploId), QStringLiteral("1.1.0"));
        QVERIFY(f->described(ExemploId).value(QStringLiteral("pendingVersion")).toString().isEmpty());
        QVERIFY(f->registry->isActive(ExemploId));
        QTRY_COMPARE_WITH_TIMEOUT(f->stateOf(ExemploId), QStringLiteral("running"), WaitMs);
    }

    void previewOfANewerVersionIsAnUpdate()
    {
        installSigned(QStringLiteral("1.0.0"));
        const QVariantMap preview = f->controller->inspectFile(QUrl::fromLocalFile(signedPackage(QStringLiteral("1.1.0"))));
        QVERIFY(preview.value(QStringLiteral("update")).toBool());
        QCOMPARE(preview.value(QStringLiteral("change")).toString(), QStringLiteral("update"));
        QCOMPARE(preview.value(QStringLiteral("installedVersion")).toString(), QStringLiteral("1.0.0"));
        const QVariantMap older =
            f->controller->inspectFile(QUrl::fromLocalFile(signedPackage(QStringLiteral("0.9.0"))));
        QCOMPARE(older.value(QStringLiteral("change")).toString(), QStringLiteral("downgrade"));
    }

    void rollBackGoesToThePreviousVersion()
    {
        QVERIFY(!f->controller->rollBack(ExemploId));
        installSigned(QStringLiteral("1.0.0"));
        installSigned(QStringLiteral("1.1.0"));
        QCOMPARE(f->described(ExemploId).value(QStringLiteral("previousVersion")).toString(), QStringLiteral("1.0.0"));
        QVERIFY(f->controller->rollBack(ExemploId));
        QCOMPARE(f->controller->installedVersion(ExemploId), QStringLiteral("1.0.0"));
        QVERIFY(f->registry->isActive(ExemploId));
    }

    void installedPluginsComeBackWhenTheFourclipOpens()
    {
        installSigned(QStringLiteral("1.0.0"));
        f->rebuild();
        QVERIFY(!f->registry->contains(ExemploId));
        f->controller->loadInstalled();
        QVERIFY(f->registry->contains(ExemploId));
        QVERIFY(!f->registry->isActive(ExemploId));
        f->registry->activateSaved();
        QVERIFY(f->registry->isActive(ExemploId));
        QVERIFY(f->registry->plugins().constFirst().toMap().value(QStringLiteral("external")).toBool());
    }

    void tamperedInstallationDoesNotRun()
    {
        installSigned(QStringLiteral("1.0.0"));
        f->reset();
        const QString manifest = QDir(f->root()).filePath(ExemploId + QStringLiteral("/1.0.0/plugin.json"));
        QFile::setPermissions(manifest, QFile::ReadOwner | QFile::WriteOwner);
        QVERIFY(pkgtest::writeFile(manifest, pkgtest::readFile(manifest) + QByteArrayLiteral("\n")));
        f->rebuild();
        f->controller->loadInstalled();
        f->registry->activateSaved();
        QVERIFY(!f->registry->isActive(ExemploId));
        QVERIFY(!f->described(ExemploId).value(QStringLiteral("problem")).toString().isEmpty());
    }

    // Um pacote que ficou no disco com o id de um plugin do 4clip (instalado antes de ele vir
    // junto) não mexe no plugin do 4clip: desinstalar ou voltar versão só cuida do disco.
    void packageWithABuiltinIdLeavesTheBuiltinAlone()
    {
        installSigned(QStringLiteral("1.0.0"));
        installSigned(QStringLiteral("1.1.0"));
        f->rebuild();
        f->registry->add(std::make_unique<Builtin>());
        f->registry->activate(ExemploId);
        f->controller->loadInstalled();
        QVERIFY(!f->described(ExemploId).value(QStringLiteral("problem")).toString().isEmpty());

        QVERIFY(f->controller->rollBack(ExemploId));
        QVERIFY(f->registry->isActive(ExemploId));
        QVERIFY(!f->registry->plugins().constFirst().toMap().value(QStringLiteral("external")).toBool());

        QVERIFY(f->controller->uninstall(ExemploId));
        QVERIFY(f->registry->contains(ExemploId));
        QVERIFY(f->registry->isActive(ExemploId));
    }

    // O arquivo foi trocado entre a prévia e o clique: não instala o que o operador não viu.
    void fileChangedAfterThePreviewIsRefused()
    {
        const QUrl file = QUrl::fromLocalFile(signedPackage(QStringLiteral("1.0.0")));
        const QString digest = f->controller->inspectFile(file).value(QStringLiteral("digest")).toString();
        f->writePackage(QStringLiteral("exemplo-1.0.0.fourclipplugin"), exemploPackage(QStringLiteral("1.1.0"), f->key));
        QVERIFY(!f->controller->installFile(file, digest));
        QVERIFY(f->controller->plugins().isEmpty());
    }

    void builtinIdCannotBeInstalled()
    {
        f->registry->add(std::make_unique<Builtin>());
        const QVariantMap preview = f->controller->inspectFile(QUrl::fromLocalFile(signedPackage(QStringLiteral("1.0.0"))));
        QVERIFY(!preview.value(QStringLiteral("canInstall")).toBool());
        QVERIFY(!f->installFile(QUrl::fromLocalFile(signedPackage(QStringLiteral("1.0.0")))));
    }
};

QTEST_MAIN(TestExternalPlugins)
#include "tst_externalplugins.moc"
