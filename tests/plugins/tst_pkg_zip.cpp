#include "PkgTestSupport.h"
#include "ZipCodec.h"
#include "ZipReader.h"
#include "ZipWriter.h"

#include <QRandomGenerator>
#include <QTemporaryDir>
#include <QtTest>

using namespace fourclip::plugin::packages;
using namespace pkgtest;

// Leitura e gravação de zip: ida e volta, e cada recusa de zip hostil (zip-slip, symlink,
// duplicados, criptografia, limites, CRC, tamanho real diferente do declarado).
class TestPkgZip : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dir;
    int m_counter = 0;

    QString save(const QByteArray &zip)
    {
        const QString path = m_dir.filePath(QStringLiteral("z%1.zip").arg(++m_counter));
        writeFile(path, zip);
        return path;
    }

    static QByteArray singleFile(const QString &name, const QByteArray &data,
                                 ZipEntry::Method method = ZipEntry::Method::Stored, quint32 mode = 0100644)
    {
        ZipWriter writer;
        writer.addFile(name, data, {method, mode});
        return writer.toByteArray();
    }

    bool opens(const QByteArray &zip, const ZipLimits &limits = {})
    {
        ZipReader reader(limits);
        return reader.open(save(zip));
    }

    // Abre (precisa abrir) e tenta ler a única entrada.
    std::optional<QByteArray> readOnly(const QByteArray &zip)
    {
        ZipReader reader;
        if (!reader.open(save(zip)))
            return std::nullopt;
        return reader.read(reader.entries().constFirst());
    }

private slots:
    void roundTripStoredAndDeflated()
    {
        QByteArray random(1024 * 1024, Qt::Uninitialized);
        QRandomGenerator(42).fillRange(reinterpret_cast<quint32 *>(random.data()), random.size() / 4);
        const QByteArray text = QByteArray("salmo 23 ").repeated(5000);
        ZipWriter writer;
        writer.addDirectory(QStringLiteral("bin"));
        writer.addFile(QStringLiteral("bin/plugin"), random, {ZipEntry::Method::Stored, 0100755});
        writer.addFile(QStringLiteral("texto.txt"), text);
        writer.addFile(QStringLiteral("vazio"), {});
        writer.addFile(QStringLiteral("acentuação/ç.txt"), QByteArrayLiteral("ç"));
        ZipReader reader;
        QVERIFY2(reader.open(save(writer.toByteArray())), qPrintable(reader.errorString()));
        QCOMPARE(reader.entries().size(), 5);
        QVERIFY(reader.entries().at(0).isDirectory());
        QCOMPARE(reader.read(*reader.find(QStringLiteral("bin/plugin"))), random);
        QCOMPARE(reader.find(QStringLiteral("bin/plugin"))->unixMode, 0100755u);
        QCOMPARE(reader.read(*reader.find(QStringLiteral("texto.txt"))), text);
        QVERIFY(reader.find(QStringLiteral("texto.txt"))->compressedSize < text.size());
        QCOMPARE(reader.read(*reader.find(QStringLiteral("vazio"))), QByteArray());
        QCOMPARE(reader.read(*reader.find(QStringLiteral("acentuação/ç.txt"))), QByteArrayLiteral("ç"));
        QVERIFY(!reader.find(QStringLiteral("nada")));
    }

    void defaultLimits()
    {
        const ZipLimits limits;
        QCOMPARE(limits.maxEntries, 2000);
        QCOMPARE(limits.maxEntrySize, 128 * ZipLimits::MiB);
        QCOMPARE(limits.maxTotalSize, 512 * ZipLimits::MiB);
    }

    void rejectsUnsafeNames_data()
    {
        QTest::addColumn<QString>("name");
        QTest::newRow("pai") << QStringLiteral("../fora");
        QTest::newRow("pai no meio") << QStringLiteral("bin/../../fora");
        QTest::newRow("pai no fim") << QStringLiteral("bin/..");
        QTest::newRow("absoluto") << QStringLiteral("/etc/passwd");
        QTest::newRow("unidade") << QStringLiteral("C:/Windows/x");
        QTest::newRow("dois pontos") << QStringLiteral("a:b");
        QTest::newRow("barra invertida") << QStringLiteral("bin\\..\\x");
        QTest::newRow("vazio") << QString();
        QTest::newRow("barra dupla") << QStringLiteral("a//b");
        QTest::newRow("ponto") << QStringLiteral("./a");
        QTest::newRow("ponto no meio") << QStringLiteral("a/./b");
        QTest::newRow("só barra") << QStringLiteral("/");
        QTest::newRow("controle") << QStringLiteral("a\nb");
    }

    void rejectsUnsafeNames()
    {
        QFETCH(QString, name);
        ZipReader reader;
        QVERIFY(!reader.open(save(singleFile(name, "x"))));
        QVERIFY(!reader.errorString().isEmpty());
    }

    void rejectsInvalidUtf8Name()
    {
        QByteArray zip = singleFile(QStringLiteral("abc"), "x");
        zip[centralHeaderOf(zip, "abc") + 46] = char(0xff);
        QVERIFY(!opens(zip));
    }

    void rejectsDuplicates_data()
    {
        QTest::addColumn<QString>("first");
        QTest::addColumn<QString>("second");
        QTest::newRow("igual") << QStringLiteral("a.txt") << QStringLiteral("a.txt");
        QTest::newRow("maiúsculas") << QStringLiteral("bin/Plugin") << QStringLiteral("bin/plugin");
        QTest::newRow("unicode NFC/NFD") << QStringLiteral("\u00e9.txt") << QStringLiteral("e\u0301.txt");
        QTest::newRow("pasta e arquivo") << QStringLiteral("bin/") << QStringLiteral("bin");
    }

    void rejectsDuplicates()
    {
        QFETCH(QString, first);
        QFETCH(QString, second);
        ZipWriter writer;
        writer.addFile(first, first.endsWith(QLatin1Char('/')) ? QByteArray() : QByteArray("1"),
                       {ZipEntry::Method::Stored, 0100644});
        writer.addFile(second, "2", {ZipEntry::Method::Stored, 0100644});
        ZipReader reader;
        QVERIFY(!reader.open(save(writer.toByteArray())));
        QVERIFY(reader.errorString().contains(second) || reader.errorString().contains(first));
    }

    void rejectsSymlink()
    {
        ZipReader reader;
        QVERIFY(!reader.open(save(singleFile(QStringLiteral("bin/plugin"), "/etc/passwd",
                                             ZipEntry::Method::Stored, 0120777))));
        QVERIFY(reader.errorString().contains(QStringLiteral("simbólicos")));
    }

    void rejectsSpecialFile()
    {
        QVERIFY(!opens(singleFile(QStringLiteral("fifo"), {}, ZipEntry::Method::Stored, 0010644)));
    }

    void rejectsEncrypted()
    {
        QByteArray zip = singleFile(QStringLiteral("a"), "segredo");
        patch16(zip, centralHeaderOf(zip, "a") + 8, 0x0801);
        QVERIFY(!opens(zip));
    }

    void rejectsEncryptedLocalHeader()
    {
        QByteArray zip = singleFile(QStringLiteral("a"), "segredo");
        patch16(zip, localHeaderOf(zip, "a") + 6, 0x0801);
        QVERIFY(!readOnly(zip));
    }

    void rejectsUnknownMethod()
    {
        QByteArray zip = singleFile(QStringLiteral("a"), "x");
        patch16(zip, centralHeaderOf(zip, "a") + 10, 12); // bzip2
        QVERIFY(!opens(zip));
    }

    void rejectsTooManyEntries()
    {
        ZipWriter writer;
        for (int i = 0; i < 2001; ++i)
            writer.addFile(QStringLiteral("f%1").arg(i), {}, {ZipEntry::Method::Stored, 0100644});
        ZipReader reader;
        QVERIFY(!reader.open(save(writer.toByteArray())));
        QVERIFY(reader.errorString().contains(QStringLiteral("demais")));
    }

    void acceptsExactlyTheEntryLimit()
    {
        ZipWriter writer;
        for (int i = 0; i < 3; ++i)
            writer.addFile(QStringLiteral("f%1").arg(i), "x");
        QVERIFY(opens(writer.toByteArray(), ZipLimits {3, 10, 100}));
        QVERIFY(!opens(writer.toByteArray(), ZipLimits {2, 10, 100}));
    }

    void rejectsEntryAboveSizeLimit()
    {
        QVERIFY(opens(singleFile(QStringLiteral("a"), QByteArray(10, 'x')), ZipLimits {10, 10, 100}));
        QVERIFY(!opens(singleFile(QStringLiteral("a"), QByteArray(11, 'x')), ZipLimits {10, 10, 100}));
    }

    void rejectsDeclaredSizeAboveDefaultLimit()
    {
        QByteArray zip = singleFile(QStringLiteral("a"), "x", ZipEntry::Method::Deflated);
        patch32(zip, centralHeaderOf(zip, "a") + 24, 129 * 1024 * 1024);
        QVERIFY(!opens(zip));
    }

    void rejectsTotalAboveLimit()
    {
        ZipWriter writer;
        writer.addFile(QStringLiteral("a"), QByteArray(10, 'x'));
        writer.addFile(QStringLiteral("b"), QByteArray(10, 'x'));
        QVERIFY(opens(writer.toByteArray(), ZipLimits {10, 10, 20}));
        QVERIFY(!opens(writer.toByteArray(), ZipLimits {10, 10, 19}));
    }

    void rejectsWrongCrc()
    {
        QByteArray zip = singleFile(QStringLiteral("a"), "louvor");
        zip[zip.indexOf("louvor")] = 'L';
        ZipReader reader;
        QVERIFY(reader.open(save(zip)));
        QVERIFY(!reader.read(reader.entries().constFirst()));
        QVERIFY(reader.errorString().contains(QStringLiteral("corrompido")));
    }

    void rejectsDeflatedSmallerThanDeclared()
    {
        QByteArray zip = singleFile(QStringLiteral("a"), QByteArray(1000, 'x'), ZipEntry::Method::Deflated);
        patch32(zip, centralHeaderOf(zip, "a") + 24, 2000);
        QVERIFY(!readOnly(zip));
    }

    // Bomba de zip: o tamanho declarado é pequeno, o fluxo descompacta muito mais.
    void rejectsDeflatedLargerThanDeclared()
    {
        QByteArray zip = singleFile(QStringLiteral("a"), QByteArray(4 * 1024 * 1024, '0'), ZipEntry::Method::Deflated);
        patch32(zip, centralHeaderOf(zip, "a") + 24, 1000);
        QVERIFY(!readOnly(zip));
    }

    void rejectsCompressedFarLargerThanDeclared()
    {
        QByteArray random(64 * 1024, Qt::Uninitialized);
        QRandomGenerator(7).fillRange(reinterpret_cast<quint32 *>(random.data()), random.size() / 4);
        QByteArray zip = singleFile(QStringLiteral("a"), random, ZipEntry::Method::Deflated);
        QVERIFY(opens(zip));
        patch32(zip, centralHeaderOf(zip, "a") + 24, 10);
        QVERIFY(!opens(zip));
    }

    // O inflate para no tamanho esperado, mesmo que o fluxo tenha muito mais.
    void inflateStopsAtExpectedSize()
    {
        const QByteArray zeros(4 * 1024 * 1024, '0');
        const QByteArray compressed = ZipCodec::deflateRaw(zeros);
        QCOMPARE(ZipCodec::inflateRaw(compressed, zeros.size()), zeros);
        QVERIFY(!ZipCodec::inflateRaw(compressed, 1000));
        QVERIFY(!ZipCodec::inflateRaw(compressed, zeros.size() + 1));
        QVERIFY(!ZipCodec::inflateRaw(QByteArrayLiteral("lixo"), 4));
        QCOMPARE(ZipCodec::inflateRaw(ZipCodec::deflateRaw({}), 0), QByteArray());
    }

    void rejectsStoredSizeMismatch()
    {
        QByteArray zip = singleFile(QStringLiteral("a"), "abc");
        patch32(zip, centralHeaderOf(zip, "a") + 24, 2);
        QVERIFY(!opens(zip));
    }

    void rejectsLocalNameDifferentFromCentral()
    {
        QByteArray zip = singleFile(QStringLiteral("abc"), "x");
        zip[localHeaderOf(zip, "abc") + 30] = 'z';
        QVERIFY(!readOnly(zip));
    }

    void rejectsDataOverlappingDirectory()
    {
        QByteArray zip = singleFile(QStringLiteral("a"), "abc");
        const qsizetype central = centralHeaderOf(zip, "a");
        patch32(zip, central + 20, 500);
        patch32(zip, central + 24, 500);
        QVERIFY(!opens(zip));
    }

    void rejectsZip64AndMultiDisk()
    {
        const QByteArray zip = singleFile(QStringLiteral("a"), "x");
        const qsizetype end = zip.lastIndexOf("PK\x05\x06");
        QByteArray zip64 = zip;
        patch16(zip64, end + 8, 0xFFFF);
        patch16(zip64, end + 10, 0xFFFF);
        QVERIFY(!opens(zip64));
        QByteArray split = zip;
        patch16(split, end + 4, 1);
        QVERIFY(!opens(split));
    }

    void rejectsNonZipAndTruncated()
    {
        QVERIFY(!opens(QByteArrayLiteral("isto não é um zip")));
        QVERIFY(!opens(QByteArray()));
        const QByteArray zip = singleFile(QStringLiteral("a"), "x");
        QVERIFY(!opens(zip.left(zip.size() - 5)));
        ZipReader reader;
        QVERIFY(!reader.open(m_dir.filePath(QStringLiteral("nao-existe.zip"))));
    }

    void acceptsComment()
    {
        QByteArray zip = singleFile(QStringLiteral("a"), "x");
        patch16(zip, zip.lastIndexOf("PK\x05\x06") + 20, 4);
        zip += "nota";
        QVERIFY(opens(zip));
    }
};

QTEST_GUILESS_MAIN(TestPkgZip)
#include "tst_pkg_zip.moc"
