#pragma once

#include <QJsonObject>
#include <QString>
#include <QUrl>

namespace fourclip {

// Estado de retomada de um envio resumable do Drive, guardado na fila como JSON: a URL da
// sessão (vale cerca de uma semana no Google; não dá acesso à conta, só a este envio), o
// tamanho total e, quando o Drive confirmou o último pedaço, o id do arquivo criado.
struct DriveUploadState
{
    QUrl session;
    qint64 size = 0;
    QString fileId;

    bool isValid() const { return session.isValid() && !session.isEmpty(); }
    bool isComplete() const { return !fileId.isEmpty(); }

    QJsonObject toJson() const;
    static DriveUploadState fromJson(const QJsonObject &json);
};

} // namespace fourclip
