#include "PackageManifestParser.h"
#include "PackageNames.h"
#include "PkgTestSupport.h"
#include "PluginPackage.h"
#include "ZipWriter.h"

#include <QJsonArray>
#include <QTemporaryDir>
#include <QtTest>

using namespace fourclip::plugin::packages;
using namespace pkgtest;

// plugin.json: o que é aceito, o que é recusado e a conversão para plugin::Manifest. Também a
// abertura do pacote quando o manifesto não bate com os arquivos.
class TestPkgManifest : public QObject
{
    Q_OBJECT

private:
    static QJsonObject with(const QString &key, const QJsonValue &value)
    {
        QJsonObject object = manifestObject();
        if (value.isUndefined())
            object.remove(key);
        else
            object.insert(key, value);
        return object;
    }

    static QJsonObject fullManifest()
    {
        QJsonObject object = manifestObject(QStringLiteral("2.10.3"));
        object.insert(QStringLiteral("permissions"), QJsonArray {QStringLiteral("secrets"), QStringLiteral("storage")});
        object.insert(QStringLiteral("events"),
                      QJsonArray {QJsonObject {{QStringLiteral("name"), QStringLiteral("exemplo.contou")},
                                               {QStringLiteral("label"), QStringLiteral("Contou")},
                                               {QStringLiteral("when"), QStringLiteral("Quando conta.")},
                                               {QStringLiteral("example"), QJsonObject {{QStringLiteral("count"), 3}}}}});
        object.insert(QStringLiteral("actions"),
                      QJsonArray {QJsonObject {{QStringLiteral("id"), QStringLiteral("io.fourclip.teste.contar")},
                                               {QStringLiteral("label"), QStringLiteral("Teste › Contar")},
                                               {QStringLiteral("icon"), QStringLiteral("next")}}});
        object.insert(QStringLiteral("inputTypes"),
                      QJsonArray {QJsonObject {{QStringLiteral("typeId"), QStringLiteral("contador")},
                                               {QStringLiteral("name"), QStringLiteral("Contador")},
                                               {QStringLiteral("category"), QStringLiteral("Plugins")},
                                               {QStringLiteral("hint"), QStringLiteral("Conta")}}});
        return object;
    }

private slots:
    void parsesFullManifest()
    {
        const auto result = PackageManifestParser::parse(toJson(fullManifest()));
        QVERIFY2(result.manifest, qPrintable(result.error));
        const PackageManifest &manifest = *result.manifest;
        QCOMPARE(manifest.id, QStringLiteral("io.fourclip.teste"));
        QCOMPARE(manifest.version, QStringLiteral("2.10.3"));
        QCOMPARE(manifest.permissions, (QStringList {QStringLiteral("secrets"), QStringLiteral("storage")}));
        QCOMPARE(manifest.events.size(), 1);
        QCOMPARE(manifest.events.first().group, QStringLiteral("church"));
        QCOMPARE(manifest.events.first().example.value(QStringLiteral("count")).toInt(), 3);
        QCOMPARE(manifest.actions.first().label, QStringLiteral("Teste › Contar"));
        QCOMPARE(manifest.inputTypes.first().typeId, QStringLiteral("contador"));
        QCOMPARE(manifest.executableFor(PluginPlatform::current()), executablePath());
        QVERIFY(manifest.executableFor(QStringLiteral("plataforma-x")).isEmpty());
    }

    void convertsToPluginManifest()
    {
        PackageManifest manifest = *PackageManifestParser::parse(toJson(fullManifest())).manifest;
        fourclip::plugin::Manifest converted = manifest.toPluginManifest();
        QCOMPARE(converted.id, manifest.id);
        QCOMPARE(converted.apiVersion, fourclip::plugin::ApiVersion);
        QCOMPARE(converted.permissions, manifest.permissions);
        QCOMPARE(converted.events.first().name, QStringLiteral("exemplo.contou"));
        manifest.apiMin = fourclip::plugin::ApiVersion + 1;
        manifest.apiMax = fourclip::plugin::ApiVersion + 3;
        QCOMPARE(manifest.toPluginManifest().apiVersion, fourclip::plugin::ApiVersion + 3);
    }

    // Feito com o SDK da versão 1 (antes do canal novo): válido, mas não roda neste 4clip. A
    // instalação recusa (PackagePreview) e, já instalado, o registro mostra o motivo.
    void apiOneManifestIsNotSupported()
    {
        QJsonObject object = manifestObject();
        object.insert(QStringLiteral("apiMin"), 1);
        object.insert(QStringLiteral("apiMax"), 1);
        const auto result = PackageManifestParser::parse(toJson(object));
        QVERIFY2(result.manifest, qPrintable(result.error));
        QVERIFY(!result.manifest->supportsApi(fourclip::plugin::ApiVersion));
        QCOMPARE(result.manifest->toPluginManifest().apiVersion, 1);
        QVERIFY(fourclip::plugin::ApiVersion != 1);
    }

    void rejectsInvalid_data()
    {
        QTest::addColumn<QByteArray>("json");
        QTest::newRow("não é json") << QByteArrayLiteral("{ quebrado");
        QTest::newRow("raiz lista") << QByteArrayLiteral("[]");
        const QList<QPair<const char *, QPair<QString, QJsonValue>>> cases = {
            {"id maiúsculo", {QStringLiteral("id"), QStringLiteral("App.4clip.Teste")}},
            {"id sem ponto", {QStringLiteral("id"), QStringLiteral("teste")}},
            {"id com ..", {QStringLiteral("id"), QStringLiteral("app..teste")}},
            {"id com barra", {QStringLiteral("id"), QStringLiteral("app.4clip/../x")}},
            {"id longo", {QStringLiteral("id"), QStringLiteral("a.") + QString(99, QLatin1Char('b'))}},
            {"sem id", {QStringLiteral("id"), QJsonValue::Undefined}},
            {"sem nome", {QStringLiteral("name"), QStringLiteral("  ")}},
            {"versão curta", {QStringLiteral("version"), QStringLiteral("1.0")}},
            {"versão com zero", {QStringLiteral("version"), QStringLiteral("01.0.0")}},
            {"versão beta", {QStringLiteral("version"), QStringLiteral("1.0.0-beta")}},
            {"versão com barra", {QStringLiteral("version"), QStringLiteral("1.0.0/..")}},
            {"apiMin zero", {QStringLiteral("apiMin"), 0}},
            {"apiMin maior", {QStringLiteral("apiMin"), fourclip::plugin::ApiVersion + 1}},
            {"apiMin texto", {QStringLiteral("apiMin"), QStringLiteral("1")}},
            {"sem apiMax", {QStringLiteral("apiMax"), QJsonValue::Undefined}},
            {"permissões objeto", {QStringLiteral("permissions"), QJsonObject {}}},
            {"permissão número", {QStringLiteral("permissions"), QJsonArray {1}}},
            {"evento sem nome", {QStringLiteral("events"), QJsonArray {QJsonObject {}}}},
            {"ação texto", {QStringLiteral("actions"), QJsonArray {QStringLiteral("x")}}},
            {"tipo sem id", {QStringLiteral("inputTypes"), QJsonArray {QJsonObject {{QStringLiteral("name"), 1}}}}},
            {"sem plataformas", {QStringLiteral("platforms"), QJsonValue::Undefined}},
            {"executável fora de bin",
             {QStringLiteral("platforms"), QJsonObject {{QStringLiteral("macos-arm64"), QStringLiteral("plugin")}}}},
            {"executável escapa de bin",
             {QStringLiteral("platforms"), QJsonObject {{QStringLiteral("macos-arm64"), QStringLiteral("bin/../x")}}}},
            {"executável absoluto",
             {QStringLiteral("platforms"), QJsonObject {{QStringLiteral("macos-arm64"), QStringLiteral("/bin/sh")}}}},
            {"executável pasta",
             {QStringLiteral("platforms"), QJsonObject {{QStringLiteral("macos-arm64"), QStringLiteral("bin/")}}}},
        };
        for (const auto &[name, change] : cases)
            QTest::newRow(name) << toJson(with(change.first, change.second));
    }

    void rejectsInvalid()
    {
        QFETCH(QByteArray, json);
        const auto result = PackageManifestParser::parse(json);
        QVERIFY(!result.manifest);
        QVERIFY(!result.error.isEmpty());
    }

    void comparesVersions()
    {
        QVERIFY(PackageNames::compareVersions(QStringLiteral("1.10.0"), QStringLiteral("1.9.0")) > 0);
        QVERIFY(PackageNames::compareVersions(QStringLiteral("1.0.0"), QStringLiteral("2.0.0")) < 0);
        QCOMPARE(PackageNames::compareVersions(QStringLiteral("3.2.1"), QStringLiteral("3.2.1")), 0);
        QVERIFY(PackageNames::isValidVersion(QStringLiteral("0.0.0")));
        QVERIFY(!PackageNames::isValidVersion(QStringLiteral("1234567.0.0")));
    }

    void knowsCurrentPlatform()
    {
        const QStringList known = {QStringLiteral("macos-arm64"), QStringLiteral("macos-x64"),
                                   QStringLiteral("windows-x64"), QStringLiteral("linux-x64"),
                                   QStringLiteral("linux-arm64")};
        QVERIFY(known.contains(PluginPlatform::current()));
    }

    void packageNeedsManifestAndExecutable()
    {
        QTemporaryDir dir;
        const Ed25519Verifier verifier = verifierFor({});
        ZipWriter writer;
        writer.addFile(executablePath(), "x");
        const QString noManifest = dir.filePath(QStringLiteral("a.fourclipplugin"));
        writeFile(noManifest, writer.toByteArray());
        QVERIFY(!PluginPackage::open(noManifest, verifier).isValid());

        ZipWriter onlyManifest;
        onlyManifest.addFile(QStringLiteral("plugin.json"), toJson(manifestObject()));
        const QString noExecutable = dir.filePath(QStringLiteral("b.fourclipplugin"));
        writeFile(noExecutable, onlyManifest.toByteArray());
        const PluginPackage package = PluginPackage::open(noExecutable, verifier);
        QVERIFY(!package.isValid());
        QVERIFY(package.errorString().contains(executablePath()));
    }

    void packageNeedsCurrentPlatform()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("p.fourclipplugin"));
        writeFile(path, buildPackage({}));
        const Ed25519Verifier verifier = verifierFor({});
        QVERIFY(PluginPackage::open(path, verifier).isValid());
        PackageOpenOptions options;
        options.platform = otherPlatform();
        const PluginPackage other = PluginPackage::open(path, verifier, options);
        QVERIFY(!other.isValid());
        QVERIFY(other.errorString().contains(otherPlatform()));
    }

    void packageRejectsInvalidManifest()
    {
        QTemporaryDir dir;
        ZipWriter writer;
        writer.addFile(QStringLiteral("plugin.json"), toJson(with(QStringLiteral("id"), QStringLiteral("x"))));
        writer.addFile(executablePath(), "x");
        const QString path = dir.filePath(QStringLiteral("p.fourclipplugin"));
        writeFile(path, writer.toByteArray());
        const PluginPackage package = PluginPackage::open(path, verifierFor({}));
        QVERIFY(!package.isValid());
        QVERIFY(package.errorString().contains(QStringLiteral("id")));
    }
};

QTEST_GUILESS_MAIN(TestPkgManifest)
#include "tst_pkg_manifest.moc"
