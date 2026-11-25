#include "ApiPairingLink.h"
#include "QrCode.h"
#include "QrCodewords.h"

#include <QTest>

using namespace fourclip;

// Gerador de QR do 4clip (modo byte, correção M, versões 1–10) sem ler a imagem: vetores da
// norma, capacidades e o link do pareamento. A leitura de verdade (CoreImage) está no
// tst_qrdecode, só no macOS.
class TestQrCode : public QObject
{
    Q_OBJECT

private slots:
    // Exemplo clássico "HELLO WORLD" 1-M (modo alfanumérico): os 16 bytes de dados e os 10 de
    // correção conhecidos. Confere o Reed-Solomon (GF(256), 0x11D) sem depender do modo.
    void reedSolomonMatchesTheKnownVector()
    {
        const QByteArray data = QByteArray::fromHex("205b0b78d172dc4d4340ec11ec11ec11");
        QCOMPARE(QrCodewords::reedSolomon(data, 10).toHex(), QByteArray("c4232777ebd7e7e25d17"));
    }

    // Capacidade do modo byte com correção M, da tabela 7 da norma.
    void picksTheSmallestVersion_data()
    {
        QTest::addColumn<int>("bytes");
        QTest::addColumn<int>("version");
        const QList<std::pair<int, int>> limits{{14, 1}, {26, 2}, {42, 3}, {62, 4}, {84, 5},
                                                {106, 6}, {122, 7}, {152, 8}, {180, 9}, {213, 10}};
        for (const auto &[bytes, version] : limits) {
            QTest::addRow("%d bytes cabem na %d", bytes, version) << bytes << version;
            if (version < QrCodewords::MaxVersion)
                QTest::addRow("%d bytes vão para a %d", bytes + 1, version + 1) << bytes + 1 << version + 1;
        }
    }
    void picksTheSmallestVersion()
    {
        QFETCH(int, bytes);
        QFETCH(int, version);
        QCOMPARE(QrCodewords::versionFor(bytes), version);
        const std::optional<QrCode> code = QrCode::encode(QByteArray(bytes, 'a'));
        QVERIFY(code);
        QCOMPARE(code->version(), version);
        QCOMPARE(code->size(), 17 + 4 * version);
        QCOMPARE(QrCodewords::encode(QByteArray(bytes, 'a'), version).size(), totalCodewords(version));
    }

    void tooLongDoesNotEncode()
    {
        QCOMPARE(QrCodewords::versionFor(214), 0);
        QVERIFY(!QrCode::encode(QByteArray(214, 'a')));
        QVERIFY(QrCodewords::encode(QByteArray(30, 'a'), 1).isEmpty()); // não cabe na versão 1
    }

    // Os três localizadores (7×7 com o centro 3×3) e o módulo escuro fixo, em qualquer versão.
    void drawsTheFixedPatterns()
    {
        const std::optional<QrCode> code = QrCode::encode(QByteArrayLiteral("fourclip://pair?host=10.0.0.2&port=4600&code=123456"));
        QVERIFY(code);
        const int last = code->size() - 1;
        for (const auto &[x, y] : QList<std::pair<int, int>>{{0, 0}, {last - 6, 0}, {0, last - 6}}) {
            QVERIFY(code->isDark(x, y));
            QVERIFY(code->isDark(x + 6, y + 6));
            QVERIFY(!code->isDark(x + 1, y + 1)); // anel claro
            QVERIFY(code->isDark(x + 3, y + 3));  // centro
        }
        QVERIFY(code->isDark(8, code->size() - 8));
        QVERIFY(!code->isDark(-1, 0)); // zona de silêncio
    }

    void maskIsChosenByPenaltyAndCanBeForced()
    {
        const QByteArray text = QByteArrayLiteral("Evento de domingo");
        const std::optional<QrCode> chosen = QrCode::encode(text);
        QVERIFY(chosen);
        QVERIFY(chosen->mask() >= 0 && chosen->mask() < QrCode::MaskCount);
        for (int mask = 0; mask < QrCode::MaskCount; ++mask)
            QCOMPARE(QrCode::encodeWithMask(text, mask)->mask(), mask);
        QVERIFY(!QrCode::encodeWithMask(text, 8));
    }

    // fourclip://pair?host=…&port=…&code=…&name=…&http=… (formato combinado com o app).
    void pairingLinkFormat()
    {
        ApiEndpoint endpoint{QStringLiteral("192.168.0.10"), 4600, 4601, QStringLiteral("MacBook da mídia")};
        QCOMPARE(ApiPairingLink::build(endpoint, QStringLiteral("482913")),
                 QStringLiteral("fourclip://pair?host=192.168.0.10&port=4600&code=482913&name=MacBook%20da%20m%C3%ADdia&http=4601"));
        endpoint.httpPort = 0;
        endpoint.name.clear();
        QCOMPARE(ApiPairingLink::build(endpoint, QStringLiteral("000001")),
                 QStringLiteral("fourclip://pair?host=192.168.0.10&port=4600&code=000001"));
    }

    void pairingLinkNeedsHostPortAndCode()
    {
        const ApiEndpoint endpoint{QStringLiteral("192.168.0.10"), 4600, 0, {}};
        QVERIFY(ApiPairingLink::build(endpoint, {}).isEmpty());
        QVERIFY(ApiPairingLink::build({{}, 4600, 0, {}}, QStringLiteral("123456")).isEmpty());
        QVERIFY(ApiPairingLink::build({QStringLiteral("10.0.0.1"), 0, 4601, {}}, QStringLiteral("123456")).isEmpty());
        // Sem rede o endereço é o loopback: um QR com ele levaria o celular a si mesmo.
        QVERIFY(ApiPairingLink::build({QStringLiteral("127.0.0.1"), 4600, 0, {}}, QStringLiteral("123456")).isEmpty());
        QVERIFY(ApiPairingLink::build({QStringLiteral("::1"), 4600, 0, {}}, QStringLiteral("123456")).isEmpty());
    }

    // Um nome enorme não cabe no QR: o link sai sem ele (é opcional) e continua legível.
    void longNameIsDroppedToFitTheQr()
    {
        const ApiEndpoint endpoint{QStringLiteral("192.168.100.200"), 4600, 4601, QString(120, QChar(0x00ED))};
        const QString link = ApiPairingLink::build(endpoint, QStringLiteral("482913"));
        QCOMPARE(link, QStringLiteral("fourclip://pair?host=192.168.100.200&port=4600&code=482913&http=4601"));
        QVERIFY(QrCode::encode(link.toUtf8()));
    }

private:
    static int totalCodewords(int version)
    {
        static const QList<int> totals{26, 44, 70, 100, 134, 172, 196, 242, 292, 346};
        return totals.at(version - 1);
    }
};

QTEST_MAIN(TestQrCode)
#include "tst_qrcode.moc"
