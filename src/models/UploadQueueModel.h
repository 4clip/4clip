#pragma once

#include "UploadJob.h"

#include <QAbstractListModel>
#include <QList>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class UploadQueue;

// A fila de envio para a nuvem na tela (Configurações › Gravação), na ordem de chegada. Segue
// os sinais por linha da UploadQueue e avisa só os papéis que mudaram (o progresso de um envio
// não redesenha a lista).
class UploadQueueModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Role {
        JobIdRole = Qt::UserRole + 1, // para App.cloudUpload.retry(id) / remove(id)
        FileNameRole,
        FilePathRole,
        KindRole,        // "program" | "iso" | "replay"
        StateRole,       // papel "uploadState": "pending" | "uploading" | "paused" | "uploaded" | "failed"
        ProgressRole,    // 0 a 1
        SizeBytesRole,   // double (arquivos de mais de 2 GB)
        SentBytesRole,   // double
        ErrorRole,       // última falha, no idioma atual (vazio sem falha)
        DestinationRole, // "s3" | "drive"
        LinkRole,        // endereço para abrir (Drive); vazio no S3, que é privado
        PlaceRole,       // onde ficou: "balde/chave" (S3) ou o nome da pasta (Drive)
        PresetRole,
        WaitingRetryRole, // esperando a próxima tentativa automática
    };

    explicit UploadQueueModel(UploadQueue *queue, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return int(m_jobs.size()); }
    // O idioma mudou: o erro de cada linha é traduzido de novo.
    void retranslate();

signals:
    void countChanged();

private:
    static QVariant value(const UploadJob &job, int role);
    static QList<int> changedRoles(const UploadJob &before, const UploadJob &after);
    void onAdded(qsizetype row);
    void onChanged(qsizetype row);
    void onRemoved(qsizetype row);

    UploadQueue *m_queue = nullptr;
    QList<UploadJob> m_jobs; // cópia do que a lista mostra, para saber o que mudou
};

} // namespace fourclip
