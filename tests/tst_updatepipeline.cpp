#include "UpdateConfig.h"
#include "UpdateFeed.h"
#include "UpdateFeedSignature.h"

#include <QDir>
#include <QFile>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;

namespace {

const QString Source = QStringLiteral(FOURCLIP_SOURCE_DIR);

// O OpenSSL 3 (pkeyutl -rawin), como no runner da release: $OPENSSL, o do Homebrew ou o do PATH.
QString findOpenSsl()
{
    QStringList candidates {qEnvironmentVariable("OPENSSL"), QStringLiteral("/opt/homebrew/opt/openssl@3/bin/openssl"),
                            QStandardPaths::findExecutable(QStringLiteral("openssl"))};
    for (const QString &candidate : candidates) {
        if (candidate.isEmpty() || !QFile::exists(candidate))
            continue;
        QProcess version;
        version.start(candidate, {QStringLiteral("version")});
        if (version.waitForFinished() && version.readAll().startsWith("OpenSSL 3"))
            return candidate;
    }
    return {};
}

QByteArray readFile(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

} // namespace

// A pipeline da release (tools/make-update-feed.py e tools/sign-update-feed.sh) e o 4clip falam a
// mesma língua: o feed que ela monta e assina com uma chave de TESTE, gerada aqui, é aceito pelo
// UpdateFeedSignature e lido pelo UpdateFeed; com a chave fora da lista embutida, ela se recusa.
class TestUpdatePipeline : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dir;
    QString m_openssl;
    QString m_python;

    QString path(const QString &name) const { return m_dir.filePath(name); }

    int run(const QString &program, const QStringList &args)
    {
        QProcess process;
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert(QStringLiteral("OPENSSL"), m_openssl);
        process.setProcessEnvironment(env);
        process.setProcessChannelMode(QProcess::ForwardedChannels);
        process.start(program, args);
        return process.waitForFinished(60000) && process.exitStatus() == QProcess::NormalExit ? process.exitCode() : -1;
    }

private slots:
    void initTestCase()
    {
#ifdef Q_OS_WIN
        QSKIP("a release assina no Linux (bash e OpenSSL 3)");
#endif
        m_openssl = findOpenSsl();
        m_python = QStandardPaths::findExecutable(QStringLiteral("python3"));
        if (m_openssl.isEmpty() || m_python.isEmpty())
            QSKIP("sem OpenSSL 3 ou python3");
        QCOMPARE(run(m_openssl, {QStringLiteral("genpkey"), QStringLiteral("-algorithm"), QStringLiteral("ed25519"),
                                 QStringLiteral("-out"), path(QStringLiteral("test-key.pem"))}),
                 0);
        QDir().mkpath(path(QStringLiteral("dist")));
        QFile package(path(QStringLiteral("dist/4clip-Linux-x86_64.AppImage")));
        QVERIFY(package.open(QIODevice::WriteOnly));
        package.write(QByteArray(5000, 'a'));
        package.close();
        QFile notes(path(QStringLiteral("notes.md")));
        QVERIFY(notes.open(QIODevice::WriteOnly));
        notes.write("## O que mudou\n* Corrige o áudio by @fulano in https://github.com/x/pull/1\n\n**Full Changelog**: x\n");
        notes.close();
        QCOMPARE(run(m_python, {Source + QStringLiteral("/tools/make-update-feed.py"), QStringLiteral("--version"),
                                QStringLiteral("0.9.0"), QStringLiteral("--base-url"),
                                QStringLiteral("https://example.org/v0.9.0"), QStringLiteral("--notes-file"),
                                path(QStringLiteral("notes.md")), QStringLiteral("--out"),
                                path(QStringLiteral("dist/4clip-update.json")),
                                path(QStringLiteral("dist/4clip-Linux-x86_64.AppImage"))}),
                 0);
    }

    void refusesAKeyTheAppDoesNotKnow()
    {
        // O arquivo de chaves de verdade: a de teste nunca está lá.
        QCOMPARE(run(QStringLiteral("/bin/bash"), {Source + QStringLiteral("/tools/sign-update-feed.sh"),
                                                  path(QStringLiteral("dist/4clip-update.json")),
                                                  path(QStringLiteral("test-key.pem")),
                                                  Source + QStringLiteral("/src/update/UpdateKeys.cpp")}),
                 1);
        QVERIFY(!QFile::exists(path(QStringLiteral("dist/4clip-update.json.sig"))));
    }

    void signedFeedIsAcceptedByTheApp()
    {
        QProcess pub;
        pub.start(m_openssl, {QStringLiteral("pkey"), QStringLiteral("-in"), path(QStringLiteral("test-key.pem")),
                              QStringLiteral("-pubout"), QStringLiteral("-outform"), QStringLiteral("DER")});
        QVERIFY(pub.waitForFinished());
        const QByteArray publicKey = pub.readAllStandardOutput().right(32);
        QFile keys(path(QStringLiteral("UpdateKeys.cpp")));
        QVERIFY(keys.open(QIODevice::WriteOnly));
        keys.write("        \"" + publicKey.toBase64() + "\",\n");
        keys.close();
        QCOMPARE(run(QStringLiteral("/bin/bash"), {Source + QStringLiteral("/tools/sign-update-feed.sh"),
                                                  path(QStringLiteral("dist/4clip-update.json")),
                                                  path(QStringLiteral("test-key.pem")), keys.fileName()}),
                 0);

        const QByteArray feed = readFile(path(QStringLiteral("dist/4clip-update.json")));
        const QByteArray signature = readFile(path(QStringLiteral("dist/4clip-update.json.sig")));
        const auto trusted = UpdateFeedSignature::trustedKeysFrom({publicKey.toBase64()});
        QCOMPARE(UpdateFeedSignature::verify(feed, signature, trusted), UpdateFeedSignature::Result::Valid);

        const UpdateFeed::Result parsed = UpdateFeed::parse(feed, QStringLiteral("linux-x86_64"));
        QCOMPARE(parsed.status, UpdateFeed::Status::Ok);
        QCOMPARE(parsed.release.version, QVersionNumber(0, 9, 0));
        QCOMPARE(parsed.release.notes, QStringLiteral("Corrige o áudio"));
        QCOMPARE(parsed.release.package.size, qint64(5000));
        QCOMPARE(parsed.release.package.url, QUrl(QStringLiteral("https://example.org/v0.9.0/4clip-Linux-x86_64.AppImage")));
        QCOMPARE(UpdateFeed::parse(feed, QStringLiteral("windows-x64")).status, UpdateFeed::Status::NoPackage);
    }
};

QTEST_GUILESS_MAIN(TestUpdatePipeline)
#include "tst_updatepipeline.moc"
