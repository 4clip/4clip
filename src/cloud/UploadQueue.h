#pragma once

#include "UploadJob.h"
#include "UploadQueueStore.h"

#include <QList>
#include <QObject>

#include <functional>

#include <optional>

namespace fourclip {

// A fila de envio em memória, gravada a cada mudança. Ordem de chegada. Sinais por linha para
// o modelo da tela (etapa 3) notificar só o que mudou.
class UploadQueue : public QObject
{
    Q_OBJECT

public:
    explicit UploadQueue(UploadQueueStore store, QObject *parent = nullptr);

    // Lê do arquivo. O que estava enviando quando o app fechou volta como pausado (retoma).
    void load();

    const QList<UploadJob> &jobs() const { return m_jobs; }
    qsizetype indexOf(const QString &id) const;
    std::optional<UploadJob> job(const QString &id) const;
    // Recusa (false) o mesmo arquivo que já está na fila e não falhou.
    bool add(const UploadJob &job);
    // Troca o item de mesmo id e grava. Ignora id desconhecido.
    void update(const UploadJob &job);
    void remove(const QString &id);

    // O primeiro que pode começar agora. `accepts` (opcional) pula os que ainda não podem, como
    // os de um destino sem credencial: esses esperam na fila em vez de falhar.
    std::optional<UploadJob> nextReady(const QDateTime &now,
                                       const std::function<bool(const UploadJob &)> &accepts = {}) const;
    // A tentativa agendada mais próxima (inválido se não há nenhuma).
    QDateTime nextAttemptAt() const;

signals:
    void jobAdded(qsizetype row);
    void jobChanged(qsizetype row);
    void jobRemoved(qsizetype row);

private:
    void save() const;

    UploadQueueStore m_store;
    QList<UploadJob> m_jobs;
};

} // namespace fourclip
