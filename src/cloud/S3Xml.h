#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

namespace fourclip {

// Parte de um envio multipart: número (1…10000), ETag (com aspas, como o S3 manda) e tamanho.
struct S3Part
{
    int number = 0;
    QByteArray etag;
    qint64 size = 0;

    bool operator==(const S3Part &) const = default;
};

struct S3PartPage
{
    QList<S3Part> parts;
    bool truncated = false;
    QString nextMarker;
};

struct S3Error
{
    QString code;    // ex.: NoSuchUpload, SignatureDoesNotMatch
    QString message;

    bool isEmpty() const { return code.isEmpty(); }
};

// XML das respostas do S3 (só o que o envio multipart usa) e o corpo do Complete.
namespace S3Xml {

QString uploadId(const QByteArray &body);       // InitiateMultipartUploadResult
S3PartPage partPage(const QByteArray &body);    // ListPartsResult
S3Error error(const QByteArray &body);          // Error (também no 200 do Complete)
QByteArray completedEtag(const QByteArray &body); // CompleteMultipartUploadResult
QByteArray completeRequest(const QList<S3Part> &parts);

} // namespace S3Xml

} // namespace fourclip
