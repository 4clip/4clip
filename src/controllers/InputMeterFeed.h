#pragma once

#include "Engine.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QPointer>

namespace fourclip {

class InputModel;

// Ponte entre o motor e quem mostra o nível de áudio de cada input (multiview; depois os
// cartões e a API). Cada consumidor pede os inputs que quer; o motor recebe a união (ordenada,
// sem repetidos, só ids que existem) e só quando ela muda. Os níveis de inputs não pedidos são
// ignorados. Input apagado ou projeto novo: os níveis somem e o pedido é refeito.
class InputMeterFeed : public QObject
{
    Q_OBJECT

public:
    InputMeterFeed(Engine *engine, const InputModel *inputs, QObject *parent = nullptr);

    // Pedido de `consumer` (lista vazia retira). Consumidor destruído retira sozinho.
    void request(const QObject *consumer, const QList<InputId> &inputs);
    // Último nível; silêncio e hasAudio false se o input não foi medido ou não foi pedido.
    InputAudioLevel level(InputId input) const;

signals:
    // Um por lote do motor em que o nível de algum input pedido mudou.
    void levelsChanged();

private:
    void onLevels(const QList<InputAudioLevel> &levels);
    void forgetMissing();
    void sendRequest();
    QList<InputId> wanted() const;

    QPointer<Engine> m_engine;
    QPointer<const InputModel> m_inputs; // de outro dono: sem ele, nenhum input existe
    QHash<const QObject *, QList<InputId>> m_requests;
    QList<InputId> m_sent; // o último pedido ao motor
    QHash<InputId, InputAudioLevel> m_levels;
};

} // namespace fourclip
