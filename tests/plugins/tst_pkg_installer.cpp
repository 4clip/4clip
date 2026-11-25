#include "InstallRecord.h"
#include "PackageInstaller.h"
#include "PkgTestSupport.h"
#include "PluginPackage.h"

#include <QDir>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>

using namespace fourclip::plugin::packages;
using namespace pkgtest;

// Instalação: pasta por versão, versões lado a lado, voltar versão, desinstalar, política para
// pacote sem assinatura e assinatura inválida, permissões dos arquivos.
class TestPkgInstaller : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_packages;
    QTemporaryDir m_root;
    TestKey m_key = TestKey::generate(QStringLiteral("loja"));
    Ed25519Verifier m_verifier = verifierFor({m_key});
    int m_counter = 0;

    QString pluginDir() const { return m_root.filePath(QStringLiteral("io.fourclip.teste")); }

    PluginPackage package(const QString &version) { return packageSignedBy(version, m_key); }
    PluginPackage unsignedPackage(const QString &version) { return packageSignedBy(version, std::nullopt); }

    PluginPackage packageSignedBy(const QString &version, const std::optional<TestKey> &key)
    {
        PackageSpec spec;
        spec.manifest = manifestObject(version);
        spec.extraFiles.insert(QStringLiteral("qml/Pagina.qml"), "Item {}");
        spec.key = key;
        const QString path = m_packages.filePath(QStringLiteral("p%1.fourclipplugin").arg(++m_counter));
        writeFile(path, buildPackage(spec));
        return PluginPackage::open(path, m_verifier);
    }

    QStringList leftovers() const
    {
        return QDir(pluginDir()).entryList({QStringLiteral(".staging-*")}, QDir::AllEntries | QDir::Hidden);
    }

private slots:
    void cleanup()
    {
        QDir(pluginDir()).removeRecursively();
    }

    void installsSignedPackage()
    {
        PackageInstaller installer(m_root.path());
        const InstallResult result = installer.install(package(QStringLiteral("1.0.0")));
        QVERIFY2(result.succeeded(), qPrintable(result.error));
        QCOMPARE(QFileInfo(result.directory).canonicalFilePath(),
                 QFileInfo(QDir(pluginDir()).filePath(QStringLiteral("1.0.0"))).canonicalFilePath());
        QVERIFY(QFile::exists(QDir(result.directory).filePath(QStringLiteral("plugin.json"))));
        QVERIFY(QFile::exists(QDir(result.directory).filePath(QStringLiteral("SIGNATURE"))));
        QCOMPARE(installer.activeVersion(QStringLiteral("io.fourclip.teste")), QStringLiteral("1.0.0"));
        const auto record = InstallRecord::load(pluginDir());
        QVERIFY(record);
        QVERIFY(record->versions.value(QStringLiteral("1.0.0")).isSigned);
        QCOMPARE(record->versions.value(QStringLiteral("1.0.0")).keyId, QStringLiteral("loja"));
        QCOMPARE(record->versions.value(QStringLiteral("1.0.0")).digest.size(), 32);
        QVERIFY(record->versions.value(QStringLiteral("1.0.0")).installedAt.isValid());
        QVERIFY(leftovers().isEmpty());
    }

    void setsOwnerOnlyPermissions()
    {
#ifdef Q_OS_WIN
        QSKIP("O Windows não tem as permissões de dono, grupo e outros do POSIX (QFile::setPermissions só liga o somente-leitura)");
#endif
        PackageInstaller installer(m_root.path());
        const InstallResult result = installer.install(package(QStringLiteral("1.0.0")));
        QVERIFY(result.succeeded());
        const QFileDevice::Permissions executable =
            QFile::permissions(QDir(result.directory).filePath(executablePath()));
        QVERIFY(executable & QFileDevice::ExeOwner);
        QVERIFY(!(executable & (QFileDevice::ExeGroup | QFileDevice::ExeOther | QFileDevice::WriteOther)));
        const QFileDevice::Permissions data =
            QFile::permissions(QDir(result.directory).filePath(QStringLiteral("qml/Pagina.qml")));
        QVERIFY(data & QFileDevice::ReadOwner);
        QVERIFY(!(data & (QFileDevice::ExeOwner | QFileDevice::ReadOther | QFileDevice::WriteOther)));
    }

    void keepsVersionsSideBySide()
    {
        PackageInstaller installer(m_root.path());
        QVERIFY(installer.install(package(QStringLiteral("1.10.0"))).succeeded());
        QVERIFY(installer.install(package(QStringLiteral("1.9.0"))).succeeded());
        QCOMPARE(installer.versions(QStringLiteral("io.fourclip.teste")),
                 (QStringList {QStringLiteral("1.9.0"), QStringLiteral("1.10.0")}));
        QCOMPARE(installer.activeVersion(QStringLiteral("io.fourclip.teste")), QStringLiteral("1.9.0"));
        QVERIFY(QFileInfo(QDir(pluginDir()).filePath(QStringLiteral("1.10.0"))).isDir());
    }

    void keepCurrentLeavesActiveVersion()
    {
        PackageInstaller installer(m_root.path());
        QVERIFY(installer.install(package(QStringLiteral("1.0.0"))).succeeded());
        InstallOptions options;
        options.activation = Activation::KeepCurrent;
        QVERIFY(installer.install(package(QStringLiteral("2.0.0")), options).succeeded());
        QCOMPARE(installer.activeVersion(QStringLiteral("io.fourclip.teste")), QStringLiteral("1.0.0"));
        QCOMPARE(installer.versions(QStringLiteral("io.fourclip.teste")).size(), 2);
    }

    void rollsBackToPreviousVersion()
    {
        PackageInstaller installer(m_root.path());
        installer.install(package(QStringLiteral("1.0.0")));
        installer.install(package(QStringLiteral("1.1.0")));
        const InstallResult result = installer.activate(QStringLiteral("io.fourclip.teste"), QStringLiteral("1.0.0"));
        QVERIFY2(result.succeeded(), qPrintable(result.error));
        QCOMPARE(installer.activeVersion(QStringLiteral("io.fourclip.teste")), QStringLiteral("1.0.0"));
        QVERIFY(!installer.activate(QStringLiteral("io.fourclip.teste"), QStringLiteral("3.0.0")).succeeded());
        QVERIFY(!installer.activate(QStringLiteral("io.fourclip.teste"), QStringLiteral("../../x")).succeeded());
        QVERIFY(!installer.activate(QStringLiteral("outro.plugin"), QStringLiteral("1.0.0")).succeeded());
        QCOMPARE(installer.activeVersion(QStringLiteral("io.fourclip.teste")), QStringLiteral("1.0.0"));
    }

    void sameVersionIsAnError()
    {
        PackageInstaller installer(m_root.path());
        QVERIFY(installer.install(package(QStringLiteral("1.0.0"))).succeeded());
        const InstallResult again = installer.install(package(QStringLiteral("1.0.0")));
        QVERIFY(!again.succeeded());
        QCOMPARE(again.error, QStringLiteral("A versão 1.0.0 de Teste já está instalada."));
        QVERIFY(leftovers().isEmpty());
    }

    void uninstallRemovesPluginFolder()
    {
        PackageInstaller installer(m_root.path());
        installer.install(package(QStringLiteral("1.0.0")));
        installer.install(package(QStringLiteral("1.1.0")));
        QVERIFY(installer.uninstall(QStringLiteral("io.fourclip.teste")).succeeded());
        QVERIFY(!QFileInfo::exists(pluginDir()));
        QVERIFY(installer.versions(QStringLiteral("io.fourclip.teste")).isEmpty());
        QVERIFY(!installer.uninstall(QStringLiteral("io.fourclip.teste")).succeeded());
    }

    void uninstallRefusesInvalidId()
    {
        QTemporaryDir outside;
        writeFile(QDir(outside.path()).filePath(QStringLiteral("importante")), "x");
        PackageInstaller installer(QDir(outside.path()).filePath(QStringLiteral("raiz")));
        QVERIFY(!installer.uninstall(QStringLiteral("..")).succeeded());
        QVERIFY(!installer.uninstall(QString()).succeeded());
        QVERIFY(QFile::exists(QDir(outside.path()).filePath(QStringLiteral("importante"))));
    }

    void refusesUnsignedByDefault()
    {
        PackageInstaller installer(m_root.path());
        const InstallResult result = installer.install(unsignedPackage(QStringLiteral("1.0.0")));
        QVERIFY(!result.succeeded());
        QCOMPARE(result.error,
                 QStringLiteral("Pacote sem assinatura da loja. Ative a opção de desenvolvedor para instalar."));
        QVERIFY(!QFileInfo::exists(QDir(pluginDir()).filePath(QStringLiteral("1.0.0"))));
    }

    void allowsUnsignedForDeveloper()
    {
        PackageInstaller installer(m_root.path());
        InstallOptions options;
        options.unsignedPolicy = UnsignedPolicy::AllowForDeveloper;
        const InstallResult result = installer.install(unsignedPackage(QStringLiteral("1.0.0")), options);
        QVERIFY2(result.succeeded(), qPrintable(result.error));
        QVERIFY(!InstallRecord::load(pluginDir())->versions.value(QStringLiteral("1.0.0")).isSigned);
        QVERIFY(!QFile::exists(QDir(result.directory).filePath(QStringLiteral("SIGNATURE"))));
    }

    void neverInstallsInvalidSignature()
    {
        const TestKey stranger = TestKey::generate(QStringLiteral("estranho"));
        PackageSpec spec;
        spec.key = stranger;
        const QString path = m_packages.filePath(QStringLiteral("estranho.fourclipplugin"));
        writeFile(path, buildPackage(spec));
        PackageInstaller installer(m_root.path());
        InstallOptions options;
        options.unsignedPolicy = UnsignedPolicy::AllowForDeveloper;
        const InstallResult result = installer.install(PluginPackage::open(path, m_verifier), options);
        QVERIFY(!result.succeeded());
        QVERIFY(result.error.contains(QStringLiteral("não conhece")));
        QVERIFY(!QFileInfo::exists(pluginDir()));
    }

    void refusesBrokenPackage()
    {
        const QString path = m_packages.filePath(QStringLiteral("quebrado.fourclipplugin"));
        writeFile(path, "não é zip");
        PackageInstaller installer(m_root.path());
        InstallOptions options;
        options.unsignedPolicy = UnsignedPolicy::AllowForDeveloper;
        QVERIFY(!installer.install(PluginPackage::open(path, m_verifier), options).succeeded());
    }

    // O arquivo muda entre abrir (prévia na tela) e instalar: nada é instalado.
    void refusesPackageChangedAfterOpening()
    {
        PackageSpec spec;
        spec.key = m_key;
        const QString path = m_packages.filePath(QStringLiteral("muda.fourclipplugin"));
        writeFile(path, buildPackage(spec));
        const PluginPackage opened = PluginPackage::open(path, m_verifier);
        QVERIFY(opened.isValid());
        spec.executable = QByteArrayLiteral("#!/bin/sh\necho outro\n");
        writeFile(path, buildPackage(spec));
        const InstallResult result = PackageInstaller(m_root.path()).install(opened);
        QVERIFY(!result.succeeded());
        QVERIFY(!QFileInfo::exists(QDir(pluginDir()).filePath(QStringLiteral("1.0.0"))));
        QVERIFY(leftovers().isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestPkgInstaller)
#include "tst_pkg_installer.moc"
