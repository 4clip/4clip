#pragma once

// Apoio aos testes dos plugins instalados (tst_externalplugins, tst_pluginstore): monta pacotes
// .4clipplugin com o executável real do plugin de exemplo e liga registro + controlador numa
// pasta temporária, com uma chave de teste confiável na configuração.

#include "ExternalPluginsController.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "MemorySecretStore.h"
#include "PluginInput.h"
#include "PluginRegistry.h"
#include "PluginSession.h"
#include "TrustedPluginKeys.h"
#include "plugins/PkgTestSupport.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QUrl>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

namespace plugintest {

using namespace fourclip;
using pkgtest::TestKey;

inline const QString ExemploId = QStringLiteral("io.fourclip.exemplo");
inline const QString ExemploType = QStringLiteral("contador");
inline const QString CountAction = QStringLiteral("io.fourclip.exemplo.contar");
inline constexpr int WaitMs = 15000;

// O plugin.json do exemplo (plugins/exemplo-externo) na versão pedida, só com esta plataforma.
inline QJsonObject exemploManifest(const QString &version)
{
    QJsonObject manifest = QJsonDocument::fromJson(pkgtest::readFile(QStringLiteral(FOURCLIP_EXEMPLO_MANIFEST))).object();
    const QString platform = plugin::packages::PluginPlatform::current();
    manifest.insert(QStringLiteral("version"), version);
    manifest.insert(QStringLiteral("platforms"),
                    QJsonObject{{platform, QStringLiteral("bin/%1/%2")
                                                .arg(platform, pkgtest::executableName(QStringLiteral("fourclip-plugin-exemplo")))}});
    return manifest;
}

inline QByteArray exemploPackage(const QString &version, const std::optional<TestKey> &key = std::nullopt,
                                 const QStringList &extraPermissions = {})
{
    QJsonObject manifest = exemploManifest(version);
    if (!extraPermissions.isEmpty()) {
        QJsonArray permissions = manifest.value(QStringLiteral("permissions")).toArray();
        for (const QString &permission : extraPermissions)
            permissions.append(permission);
        manifest.insert(QStringLiteral("permissions"), permissions);
    }
    plugin::packages::PackageBuilder builder;
    builder.addFile(QStringLiteral("plugin.json"), pkgtest::toJson(manifest));
    const QString executable = manifest.value(QStringLiteral("platforms")).toObject().constBegin().value().toString();
    builder.addFile(executable, pkgtest::readFile(QStringLiteral(FOURCLIP_EXEMPLO_EXE)));
    // O QML do pacote (página de configuração e aba), como o build monta o exemplo-externo.fourclipplugin.
    const QDir qml(QFileInfo(QStringLiteral(FOURCLIP_EXEMPLO_MANIFEST)).absoluteDir().filePath(QStringLiteral("qml")));
    for (const QString &name : qml.entryList({QStringLiteral("*.qml")}, QDir::Files, QDir::Name))
        builder.addFile(QStringLiteral("qml/%1").arg(name), pkgtest::readFile(qml.filePath(name)));
    if (key)
        builder.setSigner(key->signer(), key->id);
    return builder.build().package;
}

inline Input exemploInput(InputId id)
{
    Input input;
    input.id = id;
    input.name = QStringLiteral("Contador %1").arg(id);
    input.kind = InputKind::Plugin;
    input.settings = PluginInput::settingsFor(ExemploId, ExemploType);
    return input;
}

// Registro e controlador dos instalados sobre uma pasta temporária. Recriar (rebuild) simula
// abrir o 4clip de novo com os mesmos plugins instalados e a mesma configuração.
class Fixture
{
public:
    QTemporaryDir dir;
    TestKey key = TestKey::generate(QStringLiteral("loja-teste"));
    std::unique_ptr<QSettings> settings;
    test::FakeEngine engine;
    InputModel inputs;
    MemorySecretStore secrets;
    QList<InputId> onAir;
    std::unique_ptr<PluginRegistry> registry;
    std::unique_ptr<ExternalPluginsController> controller;

    Fixture()
    {
        settings = std::make_unique<QSettings>(dir.filePath(QStringLiteral("fourclip.ini")), QSettings::IniFormat);
        settings->setValue(TrustedPluginKeys::SettingsKey,
                           QStringList{TrustedPluginKeys::entry(key.id, key.publicBase64())});
        inputs.setInputs({exemploInput(1)});
        rebuild();
    }

    ~Fixture() { reset(); }

    // Os processos desligados ainda saem no prazo de saída: espera por eles, porque no Windows o
    // executável de um processo vivo não pode ser apagado (desinstalar, apagar a pasta do teste).
    void reset()
    {
        controller.reset();
        registry.reset();
        QVERIFY2(QTest::qWaitFor([] { return qApp->findChildren<PluginSession *>().isEmpty(); }, WaitMs),
                 "O processo do plugin não saiu no prazo");
    }

    void rebuild()
    {
        reset();
        PluginContext::Services services;
        services.inputs = &inputs;
        services.engine = &engine;
        services.secrets = &secrets;
        services.storageRoot = dir.filePath(QStringLiteral("plugins"));
        services.onAir = [this] { return onAir; };
        registry = std::make_unique<PluginRegistry>(settings.get(), services);
        ExternalPluginOptions options;
        options.restartDelayMs = 10;
        controller = std::make_unique<ExternalPluginsController>(
            ExternalPluginsController::Dependencies{settings.get(), registry.get(), &inputs, [this] { return onAir; },
                                                    root(), options});
    }

    QString root() const { return dir.filePath(QStringLiteral("plugin-packages")); }

    QString writePackage(const QString &name, const QByteArray &bytes) const
    {
        const QString path = dir.filePath(name);
        return pkgtest::writeFile(path, bytes) ? path : QString();
    }

    // Como o diálogo: confere a prévia e instala com o digest dela.
    bool installFile(const QUrl &file) const
    {
        const QString digest = controller->inspectFile(file).value(QStringLiteral("digest")).toString();
        return controller->installFile(file, digest);
    }

    QVariantMap described(const QString &id) const
    {
        for (const QVariant &item : controller->plugins()) {
            if (item.toMap().value(QStringLiteral("id")).toString() == id)
                return item.toMap();
        }
        return {};
    }

    QString stateOf(const QString &id) const { return described(id).value(QStringLiteral("state")).toString(); }
};

} // namespace plugintest
