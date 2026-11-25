#include "ApiTestRig.h"

#include <QBuffer>
#include <QImageReader>
#include <QTest>

using namespace fourclip;
using namespace fourclip::test;

namespace {

QImage solid(QColor color)
{
    QImage image(320, 180, QImage::Format_RGB32);
    image.fill(color);
    return image;
}

QImage jpegImage(const QByteArray &bytes)
{
    QImage image;
    image.loadFromData(bytes, "JPEG");
    return image;
}

bool isRed(QColor color)
{
    return color.red() > 180 && color.green() < 70 && color.blue() < 70;
}

} // namespace

// GET /api/v1/snapshot: o JPEG mais recente de cada alvo, do cache das miniaturas. O motor só
// desenha os alvos que alguém pediu nos últimos 5 s.
class TestApiSnapshots : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<ApiTestRig> rig;

    QList<int> engineKeys() const
    {
        return rig->engine->thumbnailKeys.isEmpty() ? QList<int>() : rig->engine->thumbnailKeys.constLast();
    }

    QNetworkReply *snapshot(const QString &query)
    {
        return rig->get(QStringLiteral("/api/v1/snapshot?") + query, rig->token->value());
    }

private slots:
    void init()
    {
        rig = std::make_unique<ApiTestRig>();
        rig->engine->thumbnails = true;
    }
    void cleanup() { rig.reset(); }

    void firstRequestAsksTheEngineAndWaits()
    {
        const ApiSnapshots::Snapshot first = rig->snapshots->take(ProgramThumbnailKey, 480);
        QCOMPARE(first.status, ApiSnapshots::Snapshot::Status::Pending);
        QCOMPARE(engineKeys(), QList<int>{ProgramThumbnailKey});

        emit rig->engine->thumbnailReady(ProgramThumbnailKey, solid(Qt::red));
        const ApiSnapshots::Snapshot ready = rig->snapshots->take(ProgramThumbnailKey, 480);
        QCOMPARE(ready.status, ApiSnapshots::Snapshot::Status::Ready);
        const QImage image = jpegImage(ready.jpeg);
        QCOMPARE(image.size(), QSize(480, 270));
        QVERIFY(isRed(image.pixelColor(240, 135)));
    }

    // Os quadros da tela (grade, multiview) chegam também; só os pedidos ficam guardados.
    void framesOfTargetsNobodyAskedForAreIgnored()
    {
        emit rig->engine->thumbnailReady(PreviewThumbnailKey, solid(Qt::blue));
        QCOMPARE(rig->snapshots->take(PreviewThumbnailKey, 480).status, ApiSnapshots::Snapshot::Status::Pending);
    }

    void eachNewFrameReplacesTheCachedJpeg()
    {
        rig->snapshots->take(4, 320);
        emit rig->engine->thumbnailReady(4, solid(Qt::red));
        const QByteArray red = rig->snapshots->take(4, 320).jpeg;
        QCOMPARE(rig->snapshots->take(4, 320).jpeg, red); // mesmo quadro: o mesmo JPEG
        emit rig->engine->thumbnailReady(4, solid(Qt::green));
        const QImage green = jpegImage(rig->snapshots->take(4, 320).jpeg);
        QVERIFY(green.pixelColor(160, 90).green() > 180);
    }

    // Ninguém pediu por 5 s: sai do motor e o quadro velho é esquecido.
    void unrequestedTargetsLeaveTheEngine()
    {
        rig->snapshots->take(ProgramThumbnailKey, 480);
        rig->nowMs = 3000;
        rig->snapshots->take(PreviewThumbnailKey, 480);
        emit rig->engine->thumbnailReady(ProgramThumbnailKey, solid(Qt::red));
        rig->nowMs = 5500;
        rig->snapshots->prune();
        QCOMPARE(engineKeys(), QList<int>{PreviewThumbnailKey});
        QCOMPARE(rig->snapshots->take(ProgramThumbnailKey, 480).status, ApiSnapshots::Snapshot::Status::Pending);
        rig->nowMs = 9000;
        rig->snapshots->prune();
        QCOMPARE(engineKeys(), QList<int>{ProgramThumbnailKey}); // o pedido de agora continua
    }

    // Larguras quaisquer no mesmo quadro caem nos degraus: no máximo um JPEG por degrau.
    void arbitraryWidthsShareTheWidthSteps()
    {
        rig->snapshots->take(ProgramThumbnailKey, 480);
        emit rig->engine->thumbnailReady(ProgramThumbnailKey, solid(Qt::red));
        for (int width = 640; width > 0; --width)
            rig->snapshots->take(ProgramThumbnailKey, width);
        QCOMPARE(rig->snapshots->encodedCount(), int(ApiSnapshots::Widths.size()));
        QCOMPARE(jpegImage(rig->snapshots->take(ProgramThumbnailKey, 200).jpeg).width(), 320);
    }

    // Um input pedido a cada 2 s não fica no motor a 10 quadros por segundo: sai quando chega
    // um quadro e só volta quando o guardado passa de InputRefreshMs.
    void inputsAreDrawnOnlyWhenTheirFrameIsOld()
    {
        rig->snapshots->take(4, 320);
        QCOMPARE(engineKeys(), QList<int>{4});
        emit rig->engine->thumbnailReady(4, solid(Qt::red));
        QVERIFY(engineKeys().isEmpty());
        rig->nowMs = ApiSnapshots::InputRefreshMs - 1;
        QCOMPARE(rig->snapshots->take(4, 320).status, ApiSnapshots::Snapshot::Status::Ready);
        QVERIFY(engineKeys().isEmpty());
        rig->nowMs = ApiSnapshots::InputRefreshMs;
        QCOMPARE(rig->snapshots->take(4, 320).status, ApiSnapshots::Snapshot::Status::Ready); // o velho, enquanto isso
        QCOMPARE(engineKeys(), QList<int>{4});
    }

    void programStaysWithTheEngineWhileRequested()
    {
        rig->snapshots->take(ProgramThumbnailKey, 480);
        emit rig->engine->thumbnailReady(ProgramThumbnailKey, solid(Qt::red));
        QCOMPARE(engineKeys(), QList<int>{ProgramThumbnailKey});
    }

    void requestsKeepTheKeysOfTheScreenViews()
    {
        rig->thumbnails->setRequestedKeys(this, {7});
        rig->snapshots->take(ProgramThumbnailKey, 480);
        QList<int> keys = engineKeys();
        std::sort(keys.begin(), keys.end());
        QCOMPARE(keys, (QList<int>{ProgramThumbnailKey, 7}));
        rig->thumbnails->setRequestedKeys(this, {});
        QCOMPARE(engineKeys(), QList<int>{ProgramThumbnailKey});
    }

    void engineWithoutThumbnailsIsUnavailable()
    {
        rig->engine->thumbnails = false;
        QCOMPARE(rig->snapshots->take(ProgramThumbnailKey, 480).status, ApiSnapshots::Snapshot::Status::Unavailable);
        QVERIFY(rig->engine->thumbnailKeys.isEmpty());
    }

    void parsesTargetInputAndWidth()
    {
        using Problem = ApiSnapshots::Request::Problem;
        QCOMPARE(rig->snapshots->parse(QStringLiteral("program"), {}, {}).key, ProgramThumbnailKey);
        QCOMPARE(rig->snapshots->parse(QStringLiteral("Preview"), {}, {}).key, PreviewThumbnailKey);
        QCOMPARE(rig->snapshots->parse({}, QStringLiteral("id:4"), {}).key, 4);
        QCOMPARE(rig->snapshots->parse({}, QStringLiteral("2"), {}).key, rig->inputs->inputs().at(1).id);
        QCOMPARE(rig->snapshots->parse(QStringLiteral("program"), {}, {}).width, 480);
        QCOMPARE(rig->snapshots->parse(QStringLiteral("program"), {}, QStringLiteral("2000")).width, 640);
        QCOMPARE(rig->snapshots->parse(QStringLiteral("program"), {}, QStringLiteral("10")).width, 160);
        QCOMPARE(rig->snapshots->parse(QStringLiteral("program"), {}, QStringLiteral("321")).width, 480);
        QCOMPARE(rig->snapshots->parse(QStringLiteral("program"), {}, QStringLiteral("0")).problem, Problem::BadRequest);
        QCOMPARE(rig->snapshots->parse(QStringLiteral("program"), {}, QStringLiteral("abc")).problem, Problem::BadRequest);
        QCOMPARE(rig->snapshots->parse(QStringLiteral("multiview"), {}, {}).problem, Problem::BadRequest);
        QCOMPARE(rig->snapshots->parse({}, {}, {}).problem, Problem::BadRequest);
        QCOMPARE(rig->snapshots->parse({}, QStringLiteral("id:999"), {}).problem, Problem::NotFound);
    }

    // Pela rede: 503 com Retry-After até o primeiro quadro; depois o JPEG, sem cache do navegador.
    void httpServesJpegFromTheCache()
    {
        QNetworkReply *waiting = snapshot(QStringLiteral("target=program&w=320"));
        QCOMPARE(ApiTestRig::status(waiting), 503);
        QCOMPARE(waiting->rawHeader("Retry-After"), QByteArray("1"));
        QVERIFY(!ApiTestRig::parse(QString::fromUtf8(waiting->readAll())).value(QStringLiteral("ok")).toBool());

        emit rig->engine->thumbnailReady(ProgramThumbnailKey, solid(Qt::red));
        QNetworkReply *reply = snapshot(QStringLiteral("target=program&w=320"));
        QCOMPARE(ApiTestRig::status(reply), 200);
        QCOMPARE(reply->header(QNetworkRequest::ContentTypeHeader).toString(), QStringLiteral("image/jpeg"));
        QCOMPARE(reply->rawHeader("Cache-Control"), QByteArray("no-store"));
        const QImage image = jpegImage(reply->readAll());
        QCOMPARE(image.size(), QSize(320, 180));
        QVERIFY(isRed(image.pixelColor(160, 90)));
    }

    void httpAcceptsTheTokenInTheUrl()
    {
        rig->snapshots->take(4, 480);
        emit rig->engine->thumbnailReady(4, solid(Qt::red));
        QNetworkReply *reply = rig->get(QStringLiteral("/api/v1/snapshot?input=id:4&token=") + rig->token->value());
        QCOMPARE(ApiTestRig::status(reply), 200);
    }

    void httpRefusals()
    {
        QCOMPARE(ApiTestRig::status(rig->get(QStringLiteral("/api/v1/snapshot?target=program"))), 401);
        const QString noRead = rig->tokens->issue(QStringLiteral("Sem leitura"), ApiPermission::Inputs);
        QCOMPARE(ApiTestRig::status(rig->get(QStringLiteral("/api/v1/snapshot?target=program"), noRead)), 403);
        QNetworkReply *missing = snapshot(QStringLiteral("input=id:999"));
        QCOMPARE(ApiTestRig::status(missing), 404);
        QCOMPARE(ApiTestRig::parse(QString::fromUtf8(missing->readAll())).value(QStringLiteral("error")).toString(),
                 QStringLiteral("Input não encontrado: id:999"));
        QCOMPARE(ApiTestRig::status(snapshot(QStringLiteral("target=tela"))), 400);
        QCOMPARE(ApiTestRig::status(snapshot(QStringLiteral("target=program&w=x"))), 400);
    }

    void postIsNotAllowed()
    {
        QNetworkRequest request(rig->httpUrl(QStringLiteral("/api/v1/snapshot?target=program")));
        request.setRawHeader("Authorization", "Bearer " + rig->token->value().toUtf8());
        QNetworkReply *reply = rig->network->post(request, QByteArray());
        QSignalSpy finished(reply, &QNetworkReply::finished);
        QVERIFY(finished.wait(ApiTestRig::WaitMs));
        QCOMPARE(ApiTestRig::status(reply), 405);
        QCOMPARE(reply->rawHeader("Allow"), QByteArray("GET"));
    }

    void unavailableEngineAnswers503WithLongerRetry()
    {
        rig->engine->thumbnails = false;
        QNetworkReply *reply = snapshot(QStringLiteral("target=program"));
        QCOMPARE(ApiTestRig::status(reply), 503);
        QCOMPARE(reply->rawHeader("Retry-After"), QByteArray("30"));
        QCOMPARE(ApiTestRig::parse(QString::fromUtf8(reply->readAll())).value(QStringLiteral("code")).toString(),
                 QStringLiteral("not_available"));
    }
};

QTEST_MAIN(TestApiSnapshots)
#include "tst_apisnapshots.moc"
