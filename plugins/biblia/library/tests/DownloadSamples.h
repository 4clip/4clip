#pragma once

#include "BibleError.h"
#include "BibleSamples.h"
#include "FakeTransport.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QTest>

#include <optional>

// Respostas de exemplo da API da Bíblia do Meu Hinário, para os testes da biblioteca.
namespace fourclip::biblia::samples {

inline const QString VersionsRoute = QStringLiteral("GET /api/v1/bible/versions");

inline QString packageRoute(const QString &id)
{
    return QStringLiteral("GET /api/v1/bible/versions/%1/package").arg(id);
}

inline QJsonObject versionJson(const QString &id, const QString &checksum)
{
    return {
        {QStringLiteral("id"), id},
        {QStringLiteral("name"), QStringLiteral("Bíblia de Teste")},
        {QStringLiteral("abbreviation"), QStringLiteral("BT")},
        {QStringLiteral("language"), QStringLiteral("pt-BR")},
        {QStringLiteral("revision"), QStringLiteral("1")},
        {QStringLiteral("license"), QStringLiteral("Dados sintéticos")},
        {QStringLiteral("coverage"), QStringLiteral("partial")},
        {QStringLiteral("checksum"), checksum},
    };
}

inline QJsonObject versionsBody(const QList<QJsonObject> &versions)
{
    QJsonArray data;
    for (const QJsonObject &version : versions)
        data.append(version);
    return {{QStringLiteral("schema_version"), 1}, {QStringLiteral("data"), data}};
}

// Cabeçalhos de um 200 do pacote: X-Content-SHA256 do corpo e, opcionalmente, ETag.
inline plugincommon::FakeTransport::Headers packageHeaders(const QByteArray &body, const QByteArray &etag = {})
{
    plugincommon::FakeTransport::Headers headers{{QByteArrayLiteral("X-Content-SHA256"), sha256Hex(body)}};
    if (!etag.isEmpty())
        headers.append({QByteArrayLiteral("ETag"), '"' + etag + '"'});
    return headers;
}

inline void replyPackage(plugincommon::FakeTransport &transport, const QString &id, const QByteArray &body,
    const QByteArray &etag = {})
{
    transport.reply(packageRoute(id), 200, body, QByteArrayLiteral("application/json"), packageHeaders(body, etag));
}

// Espera o callback e guarda o resultado.
template<typename T>
struct Capture
{
    std::optional<BibleResult<T>> result;
    BibleCallback<T> callback()
    {
        return [this](const BibleResult<T> &r) { result = r; };
    }
    bool wait() { return QTest::qWaitFor([this] { return result.has_value(); }); }
};

} // namespace fourclip::biblia::samples
