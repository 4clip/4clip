#pragma once

#include "Engine.h"

#include <QObject>
#include <QPointer>
#include <QString>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class NdiSourceModel;

// Fontes NDI na rede para a aba NDI do "Adicionar input" e das propriedades de um input NDI.
// Regras:
//   - só procura enquanto alguém olha: cada tela com a lista chama watch() ao aparecer e
//     unwatch() ao sumir; a procura liga com o primeiro e só desliga com o último (o painel de
//     propriedades continua procurando se o diálogo de adicionar fechar);
//   - sem o runtime do NDI pronto, watch() não faz nada (o motor nem é chamado);
//   - a lista chega pelo motor (Engine::ndiSourcesChanged) e só vale com a procura ligada; ao
//     desligar, ela é esvaziada (fontes de minutos atrás não aparecem como se estivessem lá);
//   - `searched` fica verdadeiro SettleMs depois de ligar (ou de "Procurar de novo"): o NDI leva
//     alguns segundos para ouvir a rede, e antes disso lista vazia ou fonte ausente não quer dizer
//     nada (a tela só diz "nenhuma fonte" ou "fora da rede" depois);
//   - fonte que é saída NDI de um 4clip neste computador vem marcada (`ownOutput`): escolher
//     continua permitido, o QML só avisa.
class NdiDiscoveryController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_MOC_INCLUDE("NdiSourceModel.h")

    Q_PROPERTY(fourclip::NdiSourceModel *sources READ sources CONSTANT)
    Q_PROPERTY(bool active READ active NOTIFY activeChanged)
    Q_PROPERTY(bool searched READ searched NOTIFY searchedChanged)

public:
    // O mDNS do NDI costuma responder em 1 a 3 s.
    static constexpr int SettleMs = 3000;

    // `localMachine`: como o NDI chama este computador (marca as saídas deste 4clip).
    NdiDiscoveryController(Engine *engine, const QString &localMachine, QObject *parent = nullptr);
    ~NdiDiscoveryController() override;

    NdiSourceModel *sources() const { return m_sources; }
    bool active() const { return m_active; }
    bool searched() const { return m_searched; }
    int watchers() const { return m_watchers; }

    Q_INVOKABLE void watch();
    Q_INVOKABLE void unwatch();
    // "Procurar de novo": desliga e liga a descoberta (a lista recomeça do zero).
    Q_INVOKABLE void searchAgain();

signals:
    void activeChanged();
    void searchedChanged();

private:
    bool runtimeReady() const;
    void start();
    void stop();
    void setSearched(bool searched);
    void onSources(const QList<fourclip::NdiSourceInfo> &sources);

    QPointer<Engine> m_engine;
    NdiSourceModel *m_sources = nullptr;
    QString m_localMachine;
    QTimer m_settle;
    int m_watchers = 0;
    bool m_active = false;
    bool m_searched = false;
};

} // namespace fourclip
