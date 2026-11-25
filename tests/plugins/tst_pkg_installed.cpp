#include "InstalledPlugins.h"
#include "PackageInstaller.h"
#include "PkgTestSupport.h"
#include "PluginPackage.h"

#include <QDir>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>

using namespace fourclip::plugin::packages;
using namespace pkgtest;

// Plugins instalados: leitura da versão ativa e as conferências ao carregar (arquivos
// alterados, assinatura que deixou de valer, executável sem permissão, instalação incompleta).
class TestPkgInstalled : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_packages;
    QTemporaryDir m_root;
    TestKey m_key = TestKey::generate(QStringLiteral("loja"));
    Ed25519Verifier m_verifier = verifierFor({m_key});
    QString m_versionDir;

    InstalledPlugin loadOnly(const SignatureVerifier &verifier) const
    {
        const QList<InstalledPlugin> plugins = InstalledPlugins(m_root.path(), verifier).load();
        return plugins.size() == 1 ? plugins.first() : InstalledPlugin {};
    }

    InstalledPlugin loadOnly() const { return loadOnly(m_verifier); }

    QString versionFile(const QString &name) const { return QDir(m_versionDir).filePath(name); }

    static QString tampered() { return QStringLiteral("Os arquivos do plugin foram alterados depois da instalação."); }

private slots:
    void init()
    {
        PackageSpec spec;
        spec.key = m_key;
        spec.extraFiles.insert(QStringLiteral("qml/Pagina.qml"), "Item {}");
        const QString path = m_packages.filePath(QStringLiteral("p.fourclipplugin"));
        writeFile(path, buildPackage(spec));
        const InstallResult result = PackageInstaller(m_root.path()).install(PluginPackage::open(path, m_verifier));
        QVERIFY2(result.succeeded(), qPrintable(result.error));
        m_versionDir = result.directory;
    }

    void cleanup()
    {
        QDir(m_root.filePath(QStringLiteral("io.fourclip.teste"))).removeRecursively();
    }

    void loadsInstalledPlugin()
    {
        writeFile(m_root.filePath(QStringLiteral("arquivo-solto")), "x");
        QDir(m_root.path()).mkdir(QStringLiteral("Nome Invalido"));
        const InstalledPlugin plugin = loadOnly();
        QVERIFY2(plugin.problem.isEmpty(), qPrintable(plugin.problem));
        QCOMPARE(plugin.id, QStringLiteral("io.fourclip.teste"));
        QCOMPARE(plugin.version, QStringLiteral("1.0.0"));
        QCOMPARE(plugin.manifest.name, QStringLiteral("Teste"));
        QVERIFY(plugin.isSigned);
        QCOMPARE(plugin.keyId, QStringLiteral("loja"));
        QCOMPARE(plugin.executable, versionFile(executablePath()));
        QVERIFY(QFileInfo(plugin.executable).isExecutable());
        QDir(m_root.path()).rmdir(QStringLiteral("Nome Invalido"));
    }

    void detectsChangedFile()
    {
        writeFile(versionFile(QStringLiteral("qml/Pagina.qml")), "Item { visible: false }");
        QCOMPARE(loadOnly().problem, tampered());
    }

    void detectsAddedFile()
    {
        writeFile(versionFile(QStringLiteral("bin/extra")), "x");
        QCOMPARE(loadOnly().problem, tampered());
    }

    void detectsRemovedFile()
    {
        QFile::remove(versionFile(QStringLiteral("qml/Pagina.qml")));
        QCOMPARE(loadOnly().problem, tampered());
    }

    void detectsSymlink()
    {
        QVERIFY(QFile::link(QStringLiteral("/etc/hosts"), versionFile(QStringLiteral("hosts"))));
        QCOMPARE(loadOnly().problem, tampered());
    }

    void ignoresFinderMetadata()
    {
        writeFile(versionFile(QStringLiteral(".DS_Store")), "finder");
        QVERIFY(loadOnly().problem.isEmpty());
    }

    void detectsKeyNoLongerTrusted()
    {
        const Ed25519Verifier otherKeys = verifierFor({TestKey::generate(QStringLiteral("outra"))});
        QCOMPARE(loadOnly(otherKeys).problem, QStringLiteral("A assinatura do plugin não confere mais."));
    }

    void detectsRemovedSignature()
    {
        QFile::remove(versionFile(QStringLiteral("SIGNATURE")));
        QCOMPARE(loadOnly().problem, QStringLiteral("A assinatura do plugin não confere mais."));
    }

    void detectsExecutableWithoutPermission()
    {
#ifdef Q_OS_WIN
        QSKIP("No Windows um .exe é executável pela extensão; não há permissão de execução para tirar");
#endif
        QFile::setPermissions(versionFile(executablePath()), QFileDevice::ReadOwner | QFileDevice::WriteOwner);
        QCOMPARE(loadOnly().problem,
                 QStringLiteral("O executável do plugin não foi encontrado ou não pode ser executado."));
    }

    void detectsMissingPlatform()
    {
        const QList<InstalledPlugin> plugins =
            InstalledPlugins(m_root.path(), m_verifier, otherPlatform()).load();
        QCOMPARE(plugins.size(), 1);
        QVERIFY(plugins.first().problem.contains(otherPlatform()));
    }

    void detectsMissingRecord()
    {
        QFile::remove(m_root.filePath(QStringLiteral("io.fourclip.teste/install.json")));
        QCOMPARE(loadOnly().problem, QStringLiteral("A instalação do plugin está incompleta."));
    }

    void loadsOneById()
    {
        const InstalledPlugins installed(m_root.path(), m_verifier);
        QVERIFY(installed.load(QStringLiteral("io.fourclip.teste")).problem.isEmpty());
        QVERIFY(!installed.load(QStringLiteral("../fora")).problem.isEmpty());
        QVERIFY(!installed.load(QStringLiteral("nao.instalado")).problem.isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestPkgInstalled)
#include "tst_pkg_installed.moc"
