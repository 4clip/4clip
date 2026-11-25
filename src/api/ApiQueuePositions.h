#pragma once

#include "ApiFunctions.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QStringList>

#include <optional>

namespace fourclip {

// Confere as posições da fila do hinário que HymnQueueRemove e HymnQueueMove recebem (index,
// from, to; 0 = o primeiro), para o erro dizer o motivo antes de pedir ao plugin.
// Com a fila conhecida (o state.hymnal.queue, quando a função age na apresentação que o state
// mostra), confere também se a posição existe; sem ela, só o formato. As regras da fila (o hino
// aberto não sai dela) ficam no plugin, que recusa o pedido.
class ApiQueuePositions
{
    Q_DECLARE_TR_FUNCTIONS(ApiQueuePositions)

public:
    explicit ApiQueuePositions(std::optional<QJsonArray> queue);

    // Erro (traduzido) da primeira posição inválida entre `keys`; vazio se todas valem.
    QString errorIn(const ApiParams &params, const QStringList &keys) const;

private:
    QString rangeError(int position) const;

    std::optional<QJsonArray> m_queue;
};

} // namespace fourclip
