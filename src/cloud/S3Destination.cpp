#include "S3Destination.h"

#include "Logging.h"

#include <QFileInfo>
#include <QMimeDatabase>

#include <utility>

namespace take {

namespace {

const QString UploadsParam = QStringLiteral("uploads");
const QString UploadIdParam = QStringLiteral("uploadId");
const QString PartNumberParam = QStringLiteral("partNumber");
const QString MarkerParam = QStringLiteral("part-number-marker");

CloudResult resultOf(const S3Response &response)
{
    using Status = CloudResult::Status;
    if (response.cancelled)
        return CloudResult::failure(Status::Cancelled, {});
    const S3Error error = S3Xml::error(response.body);
    if (response.status == 0)
        return CloudResult::failure(Status::Retry, S3Destination::tr("Sem conexão com o servidor: %1").arg(response.networkError));
    if (error.code == u"NoSuchUpload")
        return CloudResult::failure(Status::Restart, S3Destination::tr("O envio em partes expirou no servidor."));
    if (error.code == u"RequestTimeTooSkewed")
        return CloudResult::failure(Status::Failed, S3Destination::tr("O relógio deste computador está errado."));
    const QString detail = error.isEmpty() ? QString() : QStringLiteral(" (%1)").arg(error.message.isEmpty() ? error.code : error.message);
    const QString text = S3Destination::tr("O servidor respondeu %1%2.").arg(response.status).arg(detail);
    return CloudResult::failure(response.isTransient() ? Status::Retry : Status::Failed, text);
}

// 200 com <Error> no corpo também é falha (o Complete pode responder assim).
bool succeeded(const S3Response &response)
{
    return response.ok() && S3Xml::error(response.body).isEmpty();
}

CloudResult okWith(const S3UploadState &state)
{
    CloudResult result;
    result.state = state.toJson();
    result.confirmedBytes = state.confirmedBytes();
    return result;
}

QByteArray contentType(const QString &filePath)
{
    return QMimeDatabase().mimeTypeForFile(filePath, QMimeDatabase::MatchExtension).name().toUtf8();
}

} // namespace

S3Destination::S3Destination(QNetworkAccessManager *network, CloudClock *clock, QObject *parent)
    : S3Destination(network, clock, Options {}, parent)
{ }

S3Destination::S3Destination(QNetworkAccessManager *network, CloudClock *clock, Options options, QObject *parent)
    : QObject(parent)
    , m_client(network, clock)
    , m_options(options)
{ }

qint64 S3Destination::chunkSize(qint64 fileSize) const
{
    // Arquivo enorme (mais de 10 000 partes): partes maiores, em MiB inteiros.
    const qint64 needed = (fileSize + MaxParts - 1) / MaxParts;
    if (needed <= m_options.partSize)
        return m_options.partSize;
    return (needed + MiB - 1) / MiB * MiB;
}

void S3Destination::begin(const UploadSource &source, Done done)
{
    const QString problem = config().problem();
    if (!problem.isEmpty())
        return later(std::move(done), CloudResult::failure(CloudResult::Status::Failed, problem));
    S3UploadState state;
    state.key = config().objectKey(QFileInfo(source.filePath).fileName(), source.presetName, source.recordedAt);
    state.partSize = chunkSize(source.size);
    const S3Call call {"POST", state.key, {{UploadsParam, {}}}, {{"Content-Type", contentType(source.filePath)}}, {}, {}};
    m_client.send(call, [state, done = std::move(done)](const S3Response &response) mutable {
        if (!succeeded(response))
            return done(resultOf(response));
        state.uploadId = S3Xml::uploadId(response.body);
        if (state.uploadId.isEmpty())
            return done(CloudResult::failure(CloudResult::Status::Retry, tr("O servidor não abriu o envio em partes.")));
        qCInfo(lcCloud) << "S3: envio em partes aberto para" << state.key;
        done(okWith(state));
    });
}

void S3Destination::resume(const UploadSource &source, const QJsonObject &json, Done done)
{
    S3UploadState state = S3UploadState::fromJson(json);
    if (!state.isValid())
        return begin(source, std::move(done));
    listParts(state, {}, {}, [state, size = source.size, done = std::move(done)](const S3Response &response, QList<S3Part> parts) mutable {
        if (!succeeded(response))
            return done(resultOf(response));
        state.adoptServerParts(std::move(parts), size);
        qCInfo(lcCloud) << "S3: retomando" << state.key << "a partir de" << state.confirmedBytes() << "bytes";
        done(okWith(state));
    });
}

void S3Destination::listParts(const S3UploadState &state, const QString &marker, QList<S3Part> found,
    std::function<void(const S3Response &, QList<S3Part>)> done)
{
    S3Call call {"GET", state.key, {{UploadIdParam, state.uploadId}}, {}, {}, {}};
    if (!marker.isEmpty())
        call.query.append({MarkerParam, marker});
    m_client.send(call, [this, state, found = std::move(found), done = std::move(done)](const S3Response &response) mutable {
        if (!succeeded(response))
            return done(response, {});
        const S3PartPage page = S3Xml::partPage(response.body);
        found.append(page.parts);
        if (page.truncated && !page.nextMarker.isEmpty())
            return listParts(state, page.nextMarker, std::move(found), std::move(done));
        done(response, std::move(found));
    });
}

void S3Destination::sendChunk(const QJsonObject &json, const UploadChunk &chunk, Done done)
{
    S3UploadState state = S3UploadState::fromJson(json);
    const int number = state.partNumberAt(chunk.offset);
    if (!state.isValid() || number < 1 || number > MaxParts || chunk.data.size() > state.partSize)
        return later(std::move(done), CloudResult::failure(CloudResult::Status::Restart, tr("Pedaço fora das partes do envio.")));
    const S3Call call {"PUT", state.key, {{PartNumberParam, QString::number(number)}, {UploadIdParam, state.uploadId}},
        {{"Content-MD5", chunk.md5.toBase64()}}, chunk.data, chunk.sha256Hex};
    m_client.send(call, [state, number, size = chunk.data.size(), done = std::move(done)](const S3Response &response) mutable {
        if (!succeeded(response))
            return done(resultOf(response));
        state.confirm({number, response.headers.value("etag"), size});
        done(okWith(state));
    });
}

void S3Destination::finish(const UploadSource &source, const QJsonObject &json, Done done)
{
    const S3UploadState state = S3UploadState::fromJson(json);
    if (!state.isValid() || state.confirmedBytes() != source.size)
        return later(std::move(done), CloudResult::failure(CloudResult::Status::Restart, tr("Faltam partes para concluir o envio.")));
    const S3Call call {"POST", state.key, {{UploadIdParam, state.uploadId}}, {{"Content-Type", "application/xml"}},
        S3Xml::completeRequest(state.parts), {}};
    m_client.send(call, [this, source, state, done = std::move(done)](const S3Response &response) mutable {
        if (!succeeded(response))
            return done(resultOf(response));
        verify(source, state, S3Xml::completedEtag(response.body), std::move(done));
    });
}

void S3Destination::verify(const UploadSource &source, const S3UploadState &state, const QByteArray &etag, Done done)
{
    m_client.send({"HEAD", state.key, {}, {}, {}, {}}, [this, source, state, etag, done = std::move(done)](const S3Response &response) {
        if (!response.ok())
            return done(resultOf(response));
        const qint64 size = response.headers.value("content-length").toLongLong();
        const QByteArray remoteEtag = response.headers.value("etag");
        if (size != source.size || (!etag.isEmpty() && remoteEtag != etag)) {
            qCWarning(lcCloud) << "S3: conferência falhou para" << state.key << size << remoteEtag << etag;
            return done(CloudResult::failure(CloudResult::Status::Restart, tr("O arquivo no servidor não confere com o local.")));
        }
        CloudResult result = okWith(state);
        result.location = locationOf(state.key);
        done(result);
    });
}

void S3Destination::abort(const QJsonObject &json, Done done)
{
    const S3UploadState state = S3UploadState::fromJson(json);
    if (!state.isValid())
        return later(std::move(done), {});
    m_client.send({"DELETE", state.key, {{UploadIdParam, state.uploadId}}, {}, {}, {}},
        [done = std::move(done)](const S3Response &response) {
            const bool gone = response.ok() || response.status == 404;
            done(gone ? CloudResult {} : resultOf(response));
        });
}

void S3Destination::testConnection(Done done)
{
    const QString problem = config().problem();
    if (!problem.isEmpty())
        return later(std::move(done), CloudResult::failure(CloudResult::Status::Failed, problem));
    const S3Call call {"GET", {}, {{QStringLiteral("list-type"), QStringLiteral("2")}, {QStringLiteral("max-keys"), QStringLiteral("1")}}, {}, {}, {}};
    m_client.send(call, [done = std::move(done)](const S3Response &response) {
        done(succeeded(response) ? CloudResult {} : resultOf(response));
    });
}

void S3Destination::later(Done done, CloudResult result)
{
    QMetaObject::invokeMethod(this, [done = std::move(done), result = std::move(result)] { done(result); }, Qt::QueuedConnection);
}

CloudLocation S3Destination::locationOf(const QString &key) const
{
    return {id(), config().bucket, key, m_client.urlFor({"GET", key, {}, {}, {}, {}}).toString()};
}

} // namespace take
