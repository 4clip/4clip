#pragma once

#include "Engine.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class ThumbnailView;

// Distribui as miniaturas do motor para os ThumbnailView e para quem pede chaves sem ser uma
// view (os snapshots JPEG da API). Pede ao motor só as chaves que alguma view visível está
// mostrando ou que alguém pediu, para não renderizar o que ninguém vê.
//
// As views entram e saem em rajadas (trocar de aba recria todos os cartões; um cartão que muda
// de cena sai e volta na mesma chave). O pedido ao motor sai uma vez só, na volta do laço de
// eventos, e só se as chaves mudaram: cada pedido entra no contexto gráfico da libobs e recria
// texturas, e a thread de vídeo espera enquanto isso.
class ThumbnailHost : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    Q_PROPERTY(bool available READ available CONSTANT)

public:
    explicit ThumbnailHost(Engine *engine, QObject *parent = nullptr);

    bool available() const;
    // Se uma view da chave recebe quadros: a prévia do rascunho pode existir sem as outras.
    bool availableFor(int key) const;

    void subscribe(int key, ThumbnailView *view);
    void unsubscribe(int key, ThumbnailView *view);
    // Chaves que `owner` quer além das views (lista vazia: nenhuma). Troca as anteriores dele;
    // saem sozinhas quando `owner` é destruído. Os quadros chegam por frameReady.
    void setRequestedKeys(QObject *owner, const QList<int> &keys);

signals:
    // Todo quadro que o motor entregou (de qualquer chave pedida).
    void frameReady(int key, const QImage &image);

private:
    void deliver(int key, const QImage &image);
    void schedulePublish();
    void publishKeys();

    QPointer<Engine> m_engine;
    QHash<int, QList<QPointer<ThumbnailView>>> m_views;
    QHash<QObject *, QList<int>> m_requested;
    QTimer m_publishTimer;
    QList<int> m_published; // as últimas chaves pedidas ao motor, em ordem
};

} // namespace fourclip
