#include "PkgTestSupport.h"
#include "PluginPackage.h"

#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>

using namespace fourclip::plugin::packages;
using namespace pkgtest;

// A ferramenta fourclip-plugin-pack de ponta a ponta: gera chaves, monta pacote com e sem
// assinatura e o pacote abre no 4clip com o estado certo.
class TestPkgTool : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dir;

    static int run(const QStringList &arguments)
    {
        QProcess process;
        process.start(QStringLiteral(FOURCLIP_PLUGIN_PACK_EXE), arguments);
        if (!process.waitForFinished(30000))
            return -1;
        return process.exitStatus() == QProcess::NormalExit ? process.exitCode() : -1;
    }

    QString sourceFolder()
    {
        const QString folder = m_dir.filePath(QStringLiteral("fonte"));
        QDir().mkpath(QDir(folder).filePath(QStringLiteral("bin/%1").arg(PluginPlatform::current())));
        QDir().mkpath(QDir(folder).filePath(QStringLiteral("qml")));
        writeFile(QDir(folder).filePath(QStringLiteral("plugin.json")), toJson(manifestObject()));
        writeFile(QDir(folder).filePath(executablePath()), "#!/bin/sh\n");
        writeFile(QDir(folder).filePath(QStringLiteral("qml/Pagina.qml")), "Item {}");
        return folder;
    }

    static TrustedKeys trustedFrom(const QString &publicKeyFile)
    {
        TrustedKeys keys;
        keys.add(QStringLiteral("dev"), readFile(publicKeyFile));
        return keys;
    }

private slots:
    void generatesKeysOnce()
    {
#ifdef Q_OS_WIN
        QSKIP("O Windows não tem as permissões de grupo e outros do POSIX: a chave fica protegida pela pasta do usuário");
#endif
        const QString prefix = m_dir.filePath(QStringLiteral("unica"));
        QCOMPARE(run({QStringLiteral("--genkey"), prefix}), 0);
        const QString privateKey = prefix + QStringLiteral(".key");
        QCOMPARE(QFile::permissions(privateKey) & (QFileDevice::ReadGroup | QFileDevice::ReadOther),
                 QFileDevice::Permissions());
        QCOMPARE(QByteArray::fromBase64(readFile(privateKey).trimmed()).size(), 32);
        QCOMPARE(QByteArray::fromBase64(readFile(prefix + QStringLiteral(".pub")).trimmed()).size(), 32);
        QVERIFY(run({QStringLiteral("--genkey"), prefix}) != 0);
    }

    void packsSignedPackage()
    {
        const QString prefix = m_dir.filePath(QStringLiteral("dev"));
        QCOMPARE(run({QStringLiteral("--genkey"), prefix}), 0);
        const QString output = m_dir.filePath(QStringLiteral("assinado.fourclipplugin"));
        QCOMPARE(run({sourceFolder(), output, QStringLiteral("--sign"), prefix + QStringLiteral(".key"),
                      QStringLiteral("--key-id"), QStringLiteral("dev")}),
                 0);
        const PluginPackage package =
            PluginPackage::open(output, Ed25519Verifier(trustedFrom(prefix + QStringLiteral(".pub"))));
        QVERIFY2(package.isValid(), qPrintable(package.errorString()));
        QVERIFY(package.signature().isSigned());
        QCOMPARE(package.signature().keyId, QStringLiteral("dev"));
        QVERIFY(package.fileHashes().contains(QStringLiteral("qml/Pagina.qml")));
    }

    void packsUnsignedPackage()
    {
        const QString output = m_dir.filePath(QStringLiteral("livre.fourclipplugin"));
        QCOMPARE(run({sourceFolder(), output}), 0);
        const PluginPackage package = PluginPackage::open(output, Ed25519Verifier(TrustedKeys {}));
        QVERIFY(package.isValid());
        QCOMPARE(package.signature().state, SignatureStatus::State::Unsigned);
    }

    void refusesInvalidFolder()
    {
        const QString folder = sourceFolder();
        QFile::remove(QDir(folder).filePath(executablePath()));
        QVERIFY(run({folder, m_dir.filePath(QStringLiteral("x.fourclipplugin"))}) != 0);
        QVERIFY(!QFile::exists(m_dir.filePath(QStringLiteral("x.fourclipplugin"))));
        QVERIFY(run({sourceFolder(), m_dir.filePath(QStringLiteral("y.fourclipplugin")), QStringLiteral("--sign"),
                     m_dir.filePath(QStringLiteral("nao-existe.key")), QStringLiteral("--key-id"),
                     QStringLiteral("dev")})
                != 0);
        QVERIFY(run({}) != 0);
    }
};

QTEST_GUILESS_MAIN(TestPkgTool)
#include "tst_pkg_tool.moc"
