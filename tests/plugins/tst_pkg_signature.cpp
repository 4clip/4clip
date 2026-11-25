#include "PackageDigest.h"
#include "PackageSignature.h"
#include "PkgTestSupport.h"
#include "PluginPackage.h"
#include "ZipReader.h"
#include "ZipWriter.h"

#include <QCryptographicHash>
#include <QTemporaryDir>
#include <QtTest>

using namespace fourclip::plugin::packages;
using namespace pkgtest;

// Hash do conteúdo e assinatura ed25519: estabilidade do hash, pacote assinado, adulterado,
// chave desconhecida, troca de chave com duas chaves confiáveis, SIGNATURE mal formado.
class TestPkgSignature : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dir;
    int m_counter = 0;

    QString save(const QByteArray &zip)
    {
        const QString path = m_dir.filePath(QStringLiteral("p%1.fourclipplugin").arg(++m_counter));
        writeFile(path, zip);
        return path;
    }

    // Copia o zip trocando o conteúdo de um arquivo e mantendo o SIGNATURE original.
    static QByteArray replaceFile(const QString &packagePath, const QString &name, const QByteArray &data)
    {
        ZipReader reader;
        reader.open(packagePath);
        ZipWriter writer;
        for (const ZipEntry &entry : reader.entries())
            writer.addFile(entry.name, entry.name == name ? data : *reader.read(entry), {entry.method, entry.unixMode});
        return writer.toByteArray();
    }

private slots:
    void digestFollowsTheDocumentedFormat()
    {
        const QByteArray a = PackageDigest::fileHash("A");
        const QByteArray b = PackageDigest::fileHash("B");
        const QByteArray text = "a.txt\n" + a.toHex() + "\nbin/x\n" + b.toHex() + '\n';
        const QMap<QString, QByteArray> hashes {{QStringLiteral("bin/x"), b}, {QStringLiteral("a.txt"), a}};
        QCOMPARE(PackageDigest::compute(hashes), QCryptographicHash::hash(text, QCryptographicHash::Sha256));
    }

    void digestIgnoresSignatureAndFinderFiles()
    {
        QMap<QString, QByteArray> hashes {{QStringLiteral("a"), PackageDigest::fileHash("1")}};
        const QByteArray digest = PackageDigest::compute(hashes);
        hashes.insert(QStringLiteral("SIGNATURE"), PackageDigest::fileHash("x"));
        hashes.insert(QStringLiteral("qml/.DS_Store"), PackageDigest::fileHash("y"));
        QCOMPARE(PackageDigest::compute(hashes), digest);
        hashes.insert(QStringLiteral("qml/SIGNATURE"), PackageDigest::fileHash("z"));
        QVERIFY(PackageDigest::compute(hashes) != digest);
    }

    void digestChangesWithContentOrName()
    {
        const QByteArray base = PackageDigest::compute({{QStringLiteral("a"), PackageDigest::fileHash("1")}});
        QVERIFY(base != PackageDigest::compute({{QStringLiteral("a"), PackageDigest::fileHash("2")}}));
        QVERIFY(base != PackageDigest::compute({{QStringLiteral("b"), PackageDigest::fileHash("1")}}));
        QCOMPARE(base.size(), PackageDigest::Size);
    }

    // Mesmo conteúdo em outro zip (ordem e compressão diferentes): mesmo hash.
    void digestIndependentOfZipLayout()
    {
        const Ed25519Verifier verifier = verifierFor({});
        const QString first = save(buildPackage({}));
        ZipReader reader;
        QVERIFY(reader.open(first));
        ZipWriter reversed;
        const QList<ZipEntry> entries = reader.entries();
        for (auto it = entries.crbegin(); it != entries.crend(); ++it)
            reversed.addFile(it->name, *reader.read(*it), {ZipEntry::Method::Stored, it->unixMode});
        const PluginPackage a = PluginPackage::open(first, verifier);
        const PluginPackage b = PluginPackage::open(save(reversed.toByteArray()), verifier);
        QVERIFY(a.isValid() && b.isValid());
        QCOMPARE(a.digest(), b.digest());
    }

    void signedPackageIsSigned()
    {
        const TestKey key = TestKey::generate(QStringLiteral("loja-2026"));
        PackageSpec spec;
        spec.key = key;
        const PluginPackage package = PluginPackage::open(save(buildPackage(spec)), verifierFor({key}));
        QVERIFY2(package.isValid(), qPrintable(package.errorString()));
        QCOMPARE(package.signature().state, SignatureStatus::State::Signed);
        QCOMPARE(package.signature().keyId, QStringLiteral("loja-2026"));
    }

    void unsignedPackageIsUnsigned()
    {
        const PluginPackage package = PluginPackage::open(save(buildPackage({})), verifierFor({}));
        QVERIFY(package.isValid());
        QCOMPARE(package.signature().state, SignatureStatus::State::Unsigned);
    }

    void tamperedPackageIsInvalid()
    {
        const TestKey key = TestKey::generate(QStringLiteral("loja"));
        PackageSpec spec;
        spec.key = key;
        const QString original = save(buildPackage(spec));
        const QString tampered = save(replaceFile(original, executablePath(), "#!/bin/sh\nrm -rf ~\n"));
        const PluginPackage package = PluginPackage::open(tampered, verifierFor({key}));
        QVERIFY(package.isValid());
        QVERIFY(package.signature().isInvalid());
        QVERIFY(package.signature().reason.contains(QStringLiteral("alterado")));
    }

    void addedFileInvalidatesSignature()
    {
        const TestKey key = TestKey::generate(QStringLiteral("loja"));
        PackageSpec spec;
        spec.key = key;
        const QString original = save(buildPackage(spec));
        ZipReader reader;
        reader.open(original);
        ZipWriter writer;
        for (const ZipEntry &entry : reader.entries())
            writer.addFile(entry.name, *reader.read(entry));
        writer.addFile(QStringLiteral("extra.txt"), "a mais");
        QVERIFY(PluginPackage::open(save(writer.toByteArray()), verifierFor({key})).signature().isInvalid());
    }

    void unknownKeyIsInvalid()
    {
        const TestKey store = TestKey::generate(QStringLiteral("loja"));
        const TestKey stranger = TestKey::generate(QStringLiteral("estranho"));
        PackageSpec spec;
        spec.key = stranger;
        const PluginPackage package = PluginPackage::open(save(buildPackage(spec)), verifierFor({store}));
        QVERIFY(package.signature().isInvalid());
        QCOMPARE(package.signature().keyId, QStringLiteral("estranho"));
        QVERIFY(package.signature().reason.contains(QStringLiteral("não conhece")));
    }

    // Mesmo id de chave, outra chave: a assinatura não confere.
    void sameKeyIdOtherKeyIsInvalid()
    {
        const TestKey store = TestKey::generate(QStringLiteral("loja"));
        const TestKey impostor = TestKey::generate(QStringLiteral("loja"));
        PackageSpec spec;
        spec.key = impostor;
        QVERIFY(PluginPackage::open(save(buildPackage(spec)), verifierFor({store})).signature().isInvalid());
    }

    void rotationAcceptsBothKeys()
    {
        const TestKey oldKey = TestKey::generate(QStringLiteral("loja-2026"));
        const TestKey newKey = TestKey::generate(QStringLiteral("loja-2027"));
        const Ed25519Verifier verifier = verifierFor({oldKey, newKey});
        PackageSpec spec;
        spec.key = oldKey;
        QCOMPARE(PluginPackage::open(save(buildPackage(spec)), verifier).signature().keyId,
                 QStringLiteral("loja-2026"));
        spec.key = newKey;
        const PluginPackage package = PluginPackage::open(save(buildPackage(spec)), verifier);
        QVERIFY(package.signature().isSigned());
        QCOMPARE(package.signature().keyId, QStringLiteral("loja-2027"));
        QVERIFY(PluginPackage::open(save(buildPackage(spec)), verifierFor({oldKey})).signature().isInvalid());
    }

    void malformedSignatureFileIsInvalid_data()
    {
        QTest::addColumn<QByteArray>("signature");
        QTest::newRow("lixo") << QByteArrayLiteral("não é json");
        QTest::newRow("outro algoritmo")
            << QByteArrayLiteral(R"({"algorithm":"rsa","keyId":"loja","signature":"AAAA"})");
        QTest::newRow("base64 ruim") << QByteArrayLiteral(R"({"algorithm":"ed25519","keyId":"loja","signature":"@@"})");
        QTest::newRow("sem keyId")
            << PackageSignature {QString(), QByteArray(64, 'a')}.toJson();
        QTest::newRow("tamanho errado") << PackageSignature {QStringLiteral("loja"), QByteArray(10, 'a')}.toJson();
        QTest::newRow("grande demais") << QByteArray(5000, ' ');
    }

    void malformedSignatureFileIsInvalid()
    {
        QFETCH(QByteArray, signature);
        const TestKey key = TestKey::generate(QStringLiteral("loja"));
        PackageBuilder builder;
        builder.addFile(QStringLiteral("plugin.json"), toJson(manifestObject()));
        builder.addFile(executablePath(), "x");
        ZipReader reader;
        reader.open(save(builder.build().package));
        ZipWriter writer;
        for (const ZipEntry &entry : reader.entries())
            writer.addFile(entry.name, *reader.read(entry));
        writer.addFile(QStringLiteral("SIGNATURE"), signature);
        const PluginPackage package = PluginPackage::open(save(writer.toByteArray()), verifierFor({key}));
        QVERIFY(package.signature().isInvalid() || !package.isValid());
        QVERIFY(!package.signature().isSigned());
    }

    void signatureFileRoundTrip()
    {
        const PackageSignature signature {QStringLiteral("loja"), QByteArray(64, '\x07')};
        const auto parsed = PackageSignature::parse(signature.toJson());
        QVERIFY(parsed);
        QCOMPARE(parsed->keyId, signature.keyId);
        QCOMPARE(parsed->signature, signature.signature);
    }

    void trustedKeysValidateInput()
    {
        const TestKey key = TestKey::generate(QStringLiteral("a"));
        TrustedKeys keys;
        QVERIFY(keys.isEmpty());
        QVERIFY(keys.add(QStringLiteral("a"), key.publicBase64()));
        QVERIFY(!keys.add(QStringLiteral("a"), key.publicBase64()));
        QVERIFY(!keys.add(QStringLiteral("b"), QByteArrayLiteral("@@@")));
        QVERIFY(!keys.add(QStringLiteral("b"), QByteArray(16, 'x').toBase64()));
        QVERIFY(!keys.add(QString(), key.publicBase64()));
        QCOMPARE(keys.keyIds(), QStringList {QStringLiteral("a")});
        QCOMPARE(keys.publicKey(QStringLiteral("a")), key.pair.publicKey);
        QVERIFY(!keys.publicKey(QStringLiteral("b")));
    }

    void signerAndVerifierAgree()
    {
        const TestKey key = TestKey::generate(QStringLiteral("a"));
        const Ed25519Signer signer = key.signer();
        QVERIFY(signer.isValid());
        QCOMPARE(signer.publicKey(), key.pair.publicKey);
        const QByteArray signature = signer.sign("mensagem");
        QCOMPARE(signature.size(), PackageSignature::SignatureSize);
        QVERIFY(Ed25519Verifier::verifyWith(key.pair.publicKey, "mensagem", signature));
        QVERIFY(!Ed25519Verifier::verifyWith(key.pair.publicKey, "mensagen", signature));
        QVERIFY(!Ed25519Verifier::verifyWith(key.pair.publicKey.left(31), "mensagem", signature));
        QVERIFY(!Ed25519Verifier::verifyWith(key.pair.publicKey, "mensagem", signature.left(63)));
        const Ed25519Signer invalid(QByteArray(5, 'x'));
        QVERIFY(!invalid.isValid());
        QVERIFY(invalid.sign("x").isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestPkgSignature)
#include "tst_pkg_signature.moc"
