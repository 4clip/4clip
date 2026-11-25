#pragma once

#include "StreamDestination.h"

#include <QList>
#include <QVariantMap>

namespace fourclip {

// Configuração de transmissão do preset: destinos e comportamento.
struct StreamSettings
{
    static constexpr int MaxDestinations = 3;

    QList<StreamDestination> destinations;
    bool reconnect = true;        // tentar de novo se a internet cair
    bool recordWithStream = false; // começar a gravar junto (cópia do evento)

    bool operator==(const StreamSettings &) const = default;

    // Soma dos destinos ligados, em Mbps.
    double totalMegabits() const;
    int enabledCount() const;
    // Mixagem escolhida em cada destino ligado, na ordem (pode repetir).
    QList<int> chosenMixes() const;
    // Endereço público do primeiro destino ligado que tem um; vazio se nenhum tem.
    QString watchUrl() const;

    // Chaves: destinations (lista de StreamDestination::toMap), reconnect, recordWithStream.
    QVariantMap toMap() const;
    static StreamSettings fromMap(const QVariantMap &map);
};

} // namespace fourclip
