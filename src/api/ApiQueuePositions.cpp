#include "ApiQueuePositions.h"

namespace fourclip {

namespace {

// -1 se não é um número inteiro ≥ 0.
int positionOf(const ApiParams &params, const QString &key)
{
    bool ok = false;
    const int position = params.value(key).trimmed().toInt(&ok);
    return ok && position >= 0 ? position : -1;
}

} // namespace

ApiQueuePositions::ApiQueuePositions(std::optional<QJsonArray> queue)
    : m_queue(std::move(queue))
{
}

QString ApiQueuePositions::errorIn(const ApiParams &params, const QStringList &keys) const
{
    for (const QString &key : keys) {
        const int position = positionOf(params, key);
        if (position < 0)
            return tr("O parâmetro %1 tem que ser uma posição da fila: um número inteiro a partir de 0.").arg(key);
        if (m_queue && position >= m_queue->size())
            return rangeError(position);
    }
    return {};
}

QString ApiQueuePositions::rangeError(int position) const
{
    const qsizetype size = m_queue->size();
    if (size == 0)
        return tr("A posição %1 não existe: a fila do Hinário está vazia.").arg(position);
    if (size == 1)
        return tr("A posição %1 não existe: a fila do Hinário tem 1 hino (posição 0).").arg(position);
    return tr("A posição %1 não existe: a fila do Hinário tem %2 hinos (posições 0 a %3).")
        .arg(position)
        .arg(size)
        .arg(size - 1);
}

} // namespace fourclip
