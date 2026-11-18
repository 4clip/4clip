#include "SigV4Signer.h"

#include <QTest>
#include <QTimeZone>

using namespace take;

namespace {

// Credenciais dos exemplos publicados pela AWS ("Signature Calculations for the Authorization
// Header: Transferring Payload in a Single Chunk", exemplos do S3).
const SigV4Credentials S3Example {QStringLiteral("AKIAIOSFODNN7EXAMPLE"),
    QStringLiteral("wJalrXUtnFEMI/K7MDENG/bPxRfiCYEXAMPLEKEY"), QStringLiteral("us-east-1")};
const QDateTime S3ExampleTime(QDate(2013, 5, 24), QTime(0, 0), QTimeZone::UTC);
const QByteArray EmptyHash = "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855";

QByteArray signatureOf(const QByteArray &authorization)
{
    return authorization.mid(authorization.indexOf("Signature=") + 10);
}

SigV4Request s3Get(const QString &url, HttpHeaders extra = {})
{
    HttpHeaders headers {{"Host", QUrl(url).host().toLatin1()}};
    headers += extra;
    headers += {{"x-amz-content-sha256", EmptyHash}, {"x-amz-date", "20130524T000000Z"}};
    return {"GET", QUrl(url), headers, EmptyHash};
}

} // namespace

class TestSigV4 : public QObject
{
    Q_OBJECT

private slots:
    // "Examples of how to derive a signing key for Signature Version 4" (documentação da AWS).
    void derivesThePublishedSigningKey()
    {
        const SigV4Signer signer({QStringLiteral("AKIDEXAMPLE"), QStringLiteral("wJalrXUtnFEMI/K7MDENG+bPxRfiCYEXAMPLEKEY"),
            QStringLiteral("us-east-1"), QStringLiteral("iam")});
        QCOMPARE(signer.signingKey(QDate(2012, 2, 15)).toHex(),
            QByteArray("f4780e2d9f65fa895f9c67b32ce1baf0b0d8a43505a000a1a9e090d414db404d"));
    }

    // Exemplo "GET Object": GET /test.txt de examplebucket com Range.
    void signsTheGetObjectExample()
    {
        const SigV4Request request = s3Get(QStringLiteral("https://examplebucket.s3.amazonaws.com/test.txt"), {{"Range", "bytes=0-9"}});
        const QByteArray canonical = "GET\n/test.txt\n\nhost:examplebucket.s3.amazonaws.com\nrange:bytes=0-9\n"
            "x-amz-content-sha256:e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855\n"
            "x-amz-date:20130524T000000Z\n\nhost;range;x-amz-content-sha256;x-amz-date\n"
            "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855";
        QCOMPARE(SigV4Signer::canonicalRequest(request), canonical);

        const SigV4Signer signer(S3Example);
        QCOMPARE(signer.stringToSign(canonical, S3ExampleTime),
            QByteArray("AWS4-HMAC-SHA256\n20130524T000000Z\n20130524/us-east-1/s3/aws4_request\n"
                       "7344ae5b7ee6c3e7e6b0fe0640412a37625d1fbfff95c48bbb2dc43964946972"));
        const QByteArray authorization = signer.authorization(request, S3ExampleTime);
        QVERIFY(authorization.startsWith("AWS4-HMAC-SHA256 Credential=AKIAIOSFODNN7EXAMPLE/20130524/us-east-1/s3/aws4_request, "
                                         "SignedHeaders=host;range;x-amz-content-sha256;x-amz-date, "));
        QCOMPARE(signatureOf(authorization), QByteArray("f0e8bdb87c964420e857bd35b5d6ed310bd44f0170aba48dd91039c6036bdb41"));
    }

    // Exemplo "PUT Object": caminho com $ (codificado) e corpo assinado.
    void signsThePutObjectExample()
    {
        const QByteArray body = "Welcome to Amazon S3.";
        const QByteArray bodyHash = SigV4Signer::sha256Hex(body);
        QCOMPARE(bodyHash, QByteArray("44ce7dd67c959e0d3524ffac1771dfbba87d2b6b4b4e99e42034a8b803f8b072"));
        const SigV4Request request {"PUT", QUrl(QStringLiteral("https://examplebucket.s3.amazonaws.com/test$file.text")),
            {{"Host", "examplebucket.s3.amazonaws.com"}, {"Date", "Fri, 24 May 2013 00:00:00 GMT"},
                {"x-amz-date", "20130524T000000Z"}, {"x-amz-storage-class", "REDUCED_REDUNDANCY"},
                {"x-amz-content-sha256", bodyHash}},
            bodyHash};
        QVERIFY(SigV4Signer::canonicalRequest(request).startsWith("PUT\n/test%24file.text\n\n"));
        QCOMPARE(signatureOf(SigV4Signer(S3Example).authorization(request, S3ExampleTime)),
            QByteArray("98ad721746da40c64f1a55b78f14c238d841ea1380cd77a1b5971af0ece108bd"));
    }

    // Exemplo "GET Bucket Lifecycle": parâmetro sem valor vira "lifecycle=".
    void signsTheLifecycleExample()
    {
        const SigV4Request request = s3Get(QStringLiteral("https://examplebucket.s3.amazonaws.com/?lifecycle"));
        QCOMPARE(SigV4Signer::canonicalQuery(request.url), QByteArray("lifecycle="));
        QCOMPARE(signatureOf(SigV4Signer(S3Example).authorization(request, S3ExampleTime)),
            QByteArray("fea454ca298b7da1c68078a5d1bdbfbbe0d65c699e0f91ac7a200a0136783543"));
    }

    // Exemplo "Get Bucket (List Objects)": parâmetros em ordem.
    void signsTheListObjectsExample()
    {
        const SigV4Request request = s3Get(QStringLiteral("https://examplebucket.s3.amazonaws.com/?prefix=J&max-keys=2"));
        QCOMPARE(SigV4Signer::canonicalQuery(request.url), QByteArray("max-keys=2&prefix=J"));
        QCOMPARE(signatureOf(SigV4Signer(S3Example).authorization(request, S3ExampleTime)),
            QByteArray("34b48302e7b5fa45bde8084f4b7868a86f0a534bc59db6670ed5711ef69dc6f7"));
    }

    // aws-sig-v4-test-suite, caso get-vanilla.
    void signsTheTestSuiteGetVanilla()
    {
        const SigV4Signer signer({QStringLiteral("AKIDEXAMPLE"), QStringLiteral("wJalrXUtnFEMI/K7MDENG+bPxRfiCYEXAMPLEKEY"),
            QStringLiteral("us-east-1"), QStringLiteral("service")});
        const SigV4Request request {"GET", QUrl(QStringLiteral("https://example.amazonaws.com/")),
            {{"Host", "example.amazonaws.com"}, {"X-Amz-Date", "20150830T123600Z"}}, EmptyHash};
        QCOMPARE(signer.authorization(request, QDateTime(QDate(2015, 8, 30), QTime(12, 36), QTimeZone::UTC)),
            QByteArray("AWS4-HMAC-SHA256 Credential=AKIDEXAMPLE/20150830/us-east-1/service/aws4_request, "
                       "SignedHeaders=host;x-amz-date, Signature=5fa00fa31553b73ebf1942676e86291e8372ff2a2260956d9b8aae1d763fbf31"));
    }

    void encodesKeysWithSpacesAndAccents()
    {
        QCOMPARE(SigV4Signer::uriEncode(QStringLiteral("Evento de domingo/Gravação 1~a$.mp4").toUtf8(), true),
            QByteArray("Evento%20de%20domingo/Grava%C3%A7%C3%A3o%201~a%24.mp4"));
        QCOMPARE(SigV4Signer::uriEncode("a/b+c=d", false), QByteArray("a%2Fb%2Bc%3Dd"));
        const QUrl url(QStringLiteral("http://127.0.0.1:9000/balde/Evento de domingo/Gravação 1.mp4?uploadId=a%2Bb"));
        QCOMPARE(SigV4Signer::canonicalUri(url), QByteArray("/balde/Evento%20de%20domingo/Grava%C3%A7%C3%A3o%201.mp4"));
        QCOMPARE(SigV4Signer::canonicalQuery(url), QByteArray("uploadId=a%2Bb"));
    }

    void signAddsTheMissingHeaders()
    {
        const QUrl url(QStringLiteral("http://127.0.0.1:9000/balde/a.mp4"));
        const HttpHeaders headers = SigV4Signer(S3Example).sign({"PUT", url, {}, EmptyHash}, S3ExampleTime);
        QCOMPARE(headers.value(0), (QPair<QByteArray, QByteArray>("Host", "127.0.0.1:9000")));
        QCOMPARE(headers.value(1), (QPair<QByteArray, QByteArray>("x-amz-date", "20130524T000000Z")));
        QCOMPARE(headers.value(2), (QPair<QByteArray, QByteArray>("x-amz-content-sha256", EmptyHash)));
        QVERIFY(headers.value(3).second.contains("SignedHeaders=host;x-amz-content-sha256;x-amz-date,"));
    }
};

QTEST_GUILESS_MAIN(TestSigV4)
#include "tst_sigv4.moc"
