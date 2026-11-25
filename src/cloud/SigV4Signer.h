#pragma once

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QList>
#include <QPair>
#include <QString>
#include <QUrl>

namespace fourclip {

using HttpHeaders = QList<QPair<QByteArray, QByteArray>>;

struct SigV4Credentials
{
    QString accessKey;
    QString secretKey;
    QString region;
    QString service = QStringLiteral("s3");
};

// Um pedido HTTP do jeito que será assinado. `headers` são os cabeçalhos assinados (o Host
// incluso); `payloadHash` é o SHA-256 do corpo em hexadecimal ou UnsignedPayload.
struct SigV4Request
{
    QByteArray method;
    QUrl url;
    HttpHeaders headers;
    QByteArray payloadHash;
};

// Assinatura AWS Signature Version 4 (cabeçalho Authorization), feita à mão sobre o
// QCryptographicHash/QMessageAuthenticationCode, sem SDK. Puro: sem rede e sem relógio.
// O caminho segue a regra do S3 (codificado uma vez, sem normalizar), que vale para os
// serviços compatíveis (B2, R2, Wasabi, MinIO).
class SigV4Signer
{
public:
    static constexpr const char *Algorithm = "AWS4-HMAC-SHA256";
    static constexpr const char *UnsignedPayload = "UNSIGNED-PAYLOAD";

    explicit SigV4Signer(SigV4Credentials credentials);

    // Acrescenta Host, x-amz-date e x-amz-content-sha256 (se faltarem) e devolve os cabeçalhos
    // completos, já com o Authorization.
    HttpHeaders sign(SigV4Request request, const QDateTime &time) const;
    // Authorization de um pedido que já traz todos os cabeçalhos assinados (x-amz-date incluso).
    QByteArray authorization(const SigV4Request &request, const QDateTime &time) const;

    static QByteArray canonicalRequest(const SigV4Request &request);
    QByteArray stringToSign(const QByteArray &canonicalRequest, const QDateTime &time) const;
    QByteArray signingKey(const QDate &date) const;

    // Codificação de URI da AWS: só A–Z a–z 0–9 - _ . ~ ficam; o resto vira %XX (UTF-8,
    // maiúsculas). No caminho a barra também fica; num nome ou valor da query, vira %2F.
    static QByteArray encodePath(const QByteArray &utf8);
    static QByteArray encodeQueryValue(const QByteArray &utf8);
    static QByteArray canonicalUri(const QUrl &url);
    static QByteArray canonicalQuery(const QUrl &url);
    static QByteArray hostHeader(const QUrl &url);
    static QByteArray amzDate(const QDateTime &time);
    static QByteArray sha256Hex(const QByteArray &data);

private:
    enum class Slash { Keep, Encode };

    static QByteArray uriEncode(const QByteArray &utf8, Slash slash);
    QByteArray scope(const QDate &date) const;
    static QByteArray signedHeaderNames(const HttpHeaders &headers);

    SigV4Credentials m_credentials;
};

} // namespace fourclip
