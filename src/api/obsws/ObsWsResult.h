#pragma once

#include "ObsWsCodes.h"

#include <QJsonObject>
#include <QString>

namespace fourclip {

// O resultado de um pedido obs-websocket: o requestStatus (código e comentário) e o
// responseData. Comentário só nas falhas, em pt-BR ou no idioma do 4clip (tr).
struct ObsWsResult
{
    ObsWs::RequestStatus code = ObsWs::RequestStatus::Success;
    QString comment;
    QJsonObject data;

    bool ok() const { return code == ObsWs::RequestStatus::Success; }

    static ObsWsResult success(const QJsonObject &data = {}) { return {ObsWs::RequestStatus::Success, {}, data}; }
    static ObsWsResult failure(ObsWs::RequestStatus code, const QString &comment = {})
    {
        return {code, comment, {}};
    }
};

} // namespace fourclip
