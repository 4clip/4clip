#pragma once

#include "S3Xml.h"

#include <QJsonObject>
#include <QList>
#include <QString>

namespace fourclip {

// Estado de retomada de um envio multipart, guardado na fila como JSON (sem segredos):
// chave do objeto, uploadId, tamanho das partes e as partes que o S3 já confirmou.
struct S3UploadState
{
    QString key;
    QString uploadId;
    qint64 partSize = 0;
    QList<S3Part> parts; // em ordem, contíguas a partir da 1

    bool isValid() const { return !key.isEmpty() && !uploadId.isEmpty() && partSize > 0; }
    qint64 confirmedBytes() const;
    // Número da parte que começa em `offset`; 0 se o offset não cai no começo de uma parte.
    int partNumberAt(qint64 offset) const;
    // Guarda a parte confirmada (troca a de mesmo número e descarta as seguintes).
    void confirm(const S3Part &part);
    // Partes que o servidor tem, contíguas a partir da 1 e do tamanho certo (só a última do
    // arquivo pode ser menor). O resto será enviado de novo.
    void adoptServerParts(QList<S3Part> serverParts, qint64 fileSize);

    QJsonObject toJson() const;
    static S3UploadState fromJson(const QJsonObject &json);
};

} // namespace fourclip
