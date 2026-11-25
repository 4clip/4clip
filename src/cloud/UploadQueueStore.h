#pragma once

#include "UploadJob.h"

#include <QList>
#include <QString>

namespace fourclip {

// A fila de envio num arquivo JSON ({"version":1,"jobs":[…]}), para sobreviver ao fechar o
// app. Sem caminho, fica só na memória. Nunca guarda segredos.
class UploadQueueStore
{
public:
    explicit UploadQueueStore(QString filePath = {});

    const QString &filePath() const { return m_filePath; }
    // Arquivo ausente ou ilegível = fila vazia; itens que não se leem são ignorados.
    QList<UploadJob> load() const;
    // QSaveFile: um arquivo pela metade nunca substitui o anterior.
    bool save(const QList<UploadJob> &jobs) const;

private:
    QString m_filePath;
};

} // namespace fourclip
