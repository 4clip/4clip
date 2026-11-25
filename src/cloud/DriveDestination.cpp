#include "DriveDestination.h"

#include "Logging.h"

#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMimeDatabase>
#include <QUrlQuery>

#include <algorithm>
#include <utility>

namespace fourclip {

namespace {

constexpr int ResumeIncomplete = 308;
const QString FileFields = QStringLiteral("id,name,size,md5Checksum,webViewLink,trashed");
const QString FolderFields = QStringLiteral("id,name,trashed");

CloudMessage message(const char *text, QStringList args = {})
{
    return CloudMessage::of("DriveDestination", text, std::move(args));
}

bool isTransientReason(const QString &reason)
{
    return reason == u"rateLimitExceeded" || reason == u"userRateLimitExceeded" || reason == u"backendError";
}

CloudResult resultOf(const DriveResponse &response)
{
    using Status = CloudResult::Status;
    if (response.cancelled)
        return CloudResult::failure(Status::Cancelled, {});
    if (response.hasTokenFailure())
        return CloudResult::failure(response.token.status, response.token.error);
    if (response.status == 0)
        return CloudResult::failure(Status::Retry,
            message(QT_TRANSLATE_NOOP("DriveDestination", "Sem conexão com o Google Drive: %1"), {response.networkError}));
    const QString reason = response.errorReason();
    if (reason == u"storageQuotaExceeded")
        return CloudResult::failure(Status::Failed,
            message(QT_TRANSLATE_NOOP("DriveDestination", "Não há espaço livre no Google Drive.")));
    const bool transient = response.status >= 500 || response.status == 429 || response.status == 408 || isTransientReason(reason);
    const QString answer = response.errorMessage();
    const QString detail = answer.isEmpty() ? QString() : QStringLiteral(" (%1)").arg(answer);
    return CloudResult::failure(transient ? Status::Retry : Status::Failed,
        message(QT_TRANSLATE_NOOP("DriveDestination", "O Google Drive respondeu %1%2."), {QString::number(response.status), detail}));
}

CloudResult okWith(const DriveUploadState &state, qint64 confirmedBytes)
{
    CloudResult result;
    result.state = state.toJson();
    result.confirmedBytes = confirmedBytes;
    return result;
}

// "Range: bytes=0-524287" → 524288 bytes guardados. Sem Range, nada chegou ainda.
qint64 confirmedFromRange(const QByteArray &range)
{
    const qsizetype dash = range.lastIndexOf('-');
    if (!range.startsWith("bytes=") || dash < 0)
        return 0;
    bool ok = false;
    const qint64 last = range.mid(dash + 1).toLongLong(&ok);
    return ok ? last + 1 : 0;
}

// Resposta de um PUT na sessão (pedaço ou pergunta "bytes */total").
CloudResult progressOf(const DriveResponse &response, DriveUploadState state)
{
    if (response.status == 200 || response.status == 201) {
        state.fileId = response.json().value(QStringLiteral("id")).toString();
        if (state.fileId.isEmpty())
            return CloudResult::failure(CloudResult::Status::Retry,
                message(QT_TRANSLATE_NOOP("DriveDestination", "O Google Drive não devolveu o arquivo criado.")));
        return okWith(state, state.size);
    }
    if (response.status == ResumeIncomplete)
        return okWith(state, std::min(state.size, confirmedFromRange(response.headers.value("range"))));
    if (response.status == 404 || response.status == 410)
        return CloudResult::failure(CloudResult::Status::Restart,
            message(QT_TRANSLATE_NOOP("DriveDestination", "A sessão de envio expirou no Google Drive.")));
    // Pedaço fora do lugar (ex.: o Qt reenviou um pedido que caiu depois de o Drive guardar parte
    // dele): a retomada pergunta o que chegou e continua dali.
    if (response.status == 400)
        return CloudResult::failure(CloudResult::Status::Retry,
            message(QT_TRANSLATE_NOOP("DriveDestination", "O Google Drive recusou um pedaço; o envio continua de onde parou.")));
    return resultOf(response);
}

CloudMessage missingChunks()
{
    return message(QT_TRANSLATE_NOOP("DriveDestination", "Faltam pedaços para concluir o envio."));
}

QByteArray contentType(const QString &filePath)
{
    return QMimeDatabase().mimeTypeForFile(filePath, QMimeDatabase::MatchExtension).name().toUtf8();
}

QString filePath(const QString &fileId)
{
    return QStringLiteral("/files/") + QString::fromLatin1(QUrl::toPercentEncoding(fileId));
}

QUrl endpointUrl(const QUrl &base, const QString &path, const QUrlQuery &query)
{
    QUrl url = base;
    url.setPath(base.path() + path);
    url.setQuery(query);
    return url;
}

} // namespace

DriveDestination::DriveDestination(const Dependencies &dependencies, QObject *parent)
    : QObject(parent)
    , m_client({dependencies.network, dependencies.tokens, dependencies.clock, dependencies.limiter})
    , m_digest(this)
    , m_tokens(dependencies.tokens)
    , m_endpoints(dependencies.endpoints)
    , m_options(dependencies.options)
{ }

qint64 DriveDestination::chunkSize(qint64) const
{
    return std::max<qint64>(1, m_options.chunkSize / ChunkAlignment) * ChunkAlignment;
}

CloudMessage DriveDestination::problem() const
{
    const CloudMessage account = m_tokens->problem();
    return account.isEmpty() ? m_config.problem() : account;
}

QUrl DriveDestination::apiUrl(const QString &path, const QString &fields) const
{
    return endpointUrl(m_endpoints.api, path, QUrlQuery {{QStringLiteral("fields"), fields}});
}

void DriveDestination::begin(const UploadSource &source, Done done)
{
    if (const CloudMessage missing = problem(); !missing.isEmpty())
        return later(std::move(done), CloudResult::failure(CloudResult::Status::Failed, missing));
    const QByteArray type = contentType(source.filePath);
    const QJsonObject metadata {{QStringLiteral("name"), QFileInfo(source.filePath).fileName()},
        {QStringLiteral("parents"), QJsonArray {m_config.folderId}}, {QStringLiteral("mimeType"), QString::fromUtf8(type)}};
    const QUrlQuery query {{QStringLiteral("uploadType"), QStringLiteral("resumable")}, {QStringLiteral("fields"), QStringLiteral("id")}};
    const DriveCall call {"POST", endpointUrl(m_endpoints.upload, QStringLiteral("/files"), query),
        {{"Content-Type", "application/json; charset=UTF-8"}, {"X-Upload-Content-Type", type},
            {"X-Upload-Content-Length", QByteArray::number(source.size)}},
        QJsonDocument(metadata).toJson(QJsonDocument::Compact)};
    m_client.send(call, [size = source.size, done = std::move(done)](const DriveResponse &response) {
        if (!response.ok())
            return done(resultOf(response));
        const DriveUploadState state {QUrl::fromEncoded(response.headers.value("location"), QUrl::StrictMode), size, {}};
        if (!state.isValid())
            return done(CloudResult::failure(CloudResult::Status::Retry,
                message(QT_TRANSLATE_NOOP("DriveDestination", "O Google Drive não abriu a sessão de envio."))));
        qCInfo(lcCloud) << "Drive: sessão de envio aberta";
        done(okWith(state, 0));
    });
}

void DriveDestination::resume(const UploadSource &source, const QJsonObject &json, Done done)
{
    const DriveUploadState state = DriveUploadState::fromJson(json);
    if (!state.isValid() || state.size != source.size)
        return begin(source, std::move(done));
    queryStatus(state, [done = std::move(done)](const CloudResult &result) {
        if (result.ok())
            qCInfo(lcCloud) << "Drive: retomando a partir de" << result.confirmedBytes << "bytes";
        done(result);
    });
}

void DriveDestination::queryStatus(const DriveUploadState &state, Done done)
{
    const DriveCall call {"PUT", state.session, {{"Content-Range", "bytes */" + QByteArray::number(state.size)}}, {}};
    m_client.send(call, [state, done = std::move(done)](const DriveResponse &response) {
        done(progressOf(response, state));
    });
}

void DriveDestination::sendChunk(const QJsonObject &json, const UploadChunk &chunk, Done done)
{
    const DriveUploadState state = DriveUploadState::fromJson(json);
    const qint64 last = chunk.offset + chunk.data.size() - 1;
    if (!state.isValid() || chunk.data.isEmpty() || last >= state.size)
        return later(std::move(done), CloudResult::failure(CloudResult::Status::Restart,
            message(QT_TRANSLATE_NOOP("DriveDestination", "Pedaço fora do envio."))));
    const QByteArray range = "bytes " + QByteArray::number(chunk.offset) + '-' + QByteArray::number(last) + '/'
        + QByteArray::number(state.size);
    m_client.send({"PUT", state.session, {{"Content-Range", range}}, chunk.data},
        [state, done = std::move(done)](const DriveResponse &response) { done(progressOf(response, state)); });
}

void DriveDestination::finish(const UploadSource &source, const QJsonObject &json, Done done)
{
    const DriveUploadState state = DriveUploadState::fromJson(json);
    if (!state.isValid())
        return later(std::move(done), CloudResult::failure(CloudResult::Status::Restart, missingChunks()));
    if (state.isComplete())
        return verify(source, state.fileId, std::move(done));
    // Arquivo vazio, ou o último pedaço chegou sem a resposta: a pergunta conclui ou mostra o que falta.
    queryStatus(state, [this, source, done = std::move(done)](const CloudResult &result) {
        const DriveUploadState current = DriveUploadState::fromJson(result.state);
        if (!result.ok())
            return done(result);
        if (!current.isComplete())
            return done(CloudResult::failure(CloudResult::Status::Restart, missingChunks()));
        verify(source, current.fileId, done);
    });
}

void DriveDestination::verify(const UploadSource &source, const QString &fileId, Done done)
{
    m_client.send({"GET", apiUrl(filePath(fileId), FileFields), {}, {}}, [this, source, done = std::move(done)](const DriveResponse &response) {
        if (response.status == 404)
            return done(CloudResult::failure(CloudResult::Status::Restart,
                message(QT_TRANSLATE_NOOP("DriveDestination", "O arquivo enviado sumiu do Google Drive."))));
        if (!response.ok())
            return done(resultOf(response));
        compareWithLocal(source, response.json(), done);
    });
}

void DriveDestination::compareWithLocal(const UploadSource &source, const QJsonObject &remote, Done done)
{
    m_comparing = std::move(done);
    m_digest.md5(source.filePath, [this, source, remote](const FileDigest::Result &local) {
        Done answer = std::exchange(m_comparing, {});
        if (!local.error.isEmpty())
            return answer(CloudResult::failure(CloudResult::Status::Failed, local.error));
        const QString fileId = remote.value(QStringLiteral("id")).toString();
        const QString remoteMd5 = remote.value(QStringLiteral("md5Checksum")).toString();
        const bool sameSize = remote.value(QStringLiteral("size")).toString().toLongLong() == local.size && local.size == source.size;
        if (!sameSize || (!remoteMd5.isEmpty() && remoteMd5.toLatin1() != local.md5Hex)) {
            qCWarning(lcCloud) << "Drive: conferência falhou para" << fileId << remote << local.md5Hex;
            discardRemote(fileId);
            return answer(CloudResult::failure(CloudResult::Status::Restart,
                message(QT_TRANSLATE_NOOP("DriveDestination", "O arquivo no Google Drive não confere com o local."))));
        }
        CloudResult result;
        result.confirmedBytes = local.size;
        result.location = locationOf(remote);
        answer(result);
    });
}

void DriveDestination::discardRemote(const QString &fileId)
{
    // A cópia errada não fica na pasta do operador; a próxima tentativa envia de novo.
    m_client.send({"DELETE", endpointUrl(m_endpoints.api, filePath(fileId), {}), {}, {}, RequestLane::Control},
        [](const DriveResponse &) { });
}

CloudLocation DriveDestination::locationOf(const QJsonObject &remote) const
{
    return {id(), m_config.folderName, remote.value(QStringLiteral("id")).toString(),
        remote.value(QStringLiteral("webViewLink")).toString()};
}

void DriveDestination::abort(const QJsonObject &json, Done done)
{
    const DriveUploadState state = DriveUploadState::fromJson(json);
    if (!state.isValid() || state.isComplete())
        return later(std::move(done), {});
    // O Drive responde 499 ao cancelar a sessão; qualquer resposta encerra.
    m_client.send({"DELETE", state.session, {}, {}, RequestLane::Control},
        [done = std::move(done)](const DriveResponse &) { done({}); });
}

void DriveDestination::testConnection(Done done)
{
    if (const CloudMessage missing = problem(); !missing.isEmpty())
        return later(std::move(done), CloudResult::failure(CloudResult::Status::Failed, missing));
    const DriveCall call {"GET", apiUrl(filePath(m_config.folderId), FolderFields), {}, {}, RequestLane::Control};
    m_client.send(call, [done = std::move(done)](const DriveResponse &response) {
        const bool trashed = response.json().value(QStringLiteral("trashed")).toBool();
        if (response.status == 404 || (response.ok() && trashed))
            return done(CloudResult::failure(CloudResult::Status::Failed,
                message(QT_TRANSLATE_NOOP("DriveDestination", "A pasta escolhida não está mais no Google Drive."))));
        done(response.ok() ? CloudResult {} : resultOf(response));
    });
}

void DriveDestination::cancel()
{
    m_client.cancel();
    if (!m_comparing)
        return;
    m_digest.cancel();
    later(std::exchange(m_comparing, {}), CloudResult::failure(CloudResult::Status::Cancelled, {}));
}

void DriveDestination::later(Done done, CloudResult result)
{
    QMetaObject::invokeMethod(this, [done = std::move(done), result = std::move(result)] { done(result); }, Qt::QueuedConnection);
}

} // namespace fourclip
