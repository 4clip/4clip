#pragma once

#include "Engine.h"
#include "NdiSourceName.h"

#include <QObject>
#include <QPointer>
#include <QString>
#include <QtQml/qqmlregistration.h>

namespace take {

class NdiSourceModel;

// Fontes NDI na rede para a aba NDI do "Adicionar input" (e das propriedades de um input NDI).
// Regras:
//   - só procura enquanto alguém olha: o QML liga `active` com a lista na tela e desliga ao
//     sair dela (ciclo de vida de tela, como o DraftPreviewController); abrir outro preset
//     também desliga;
//   - sem o runtime do NDI pronto, ligar não faz nada (o motor nem é chamado);
//   - a lista chega pelo motor (Engine::ndiSourcesChanged) e só vale com `active` ligado; ao
//     desligar, ela é esvaziada (fontes de minutos atrás não aparecem como se estivessem lá);
//   - fonte que é saída NDI de um Take neste computador vem marcada (`ownOutput`): escolher
//     continua permitido, o QML só avisa.
class NdiDiscoveryController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_MOC_INCLUDE("NdiSourceModel.h")

    Q_PROPERTY(take::NdiSourceModel *sources READ sources CONSTANT)
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)

public:
    // `localMachine`: como o NDI chama este computador (os testes passam um fixo).
    explicit NdiDiscoveryController(Engine *engine, QObject *parent = nullptr,
                                    const QString &localMachine = NdiSourceName::localMachine());
    ~NdiDiscoveryController() override;

    NdiSourceModel *sources() const { return m_sources; }
    bool active() const { return m_active; }
    void setActive(bool active);

    // "Procurar de novo": desliga e liga a descoberta (a lista recomeça do zero).
    Q_INVOKABLE void searchAgain();

signals:
    void activeChanged();

private:
    bool runtimeReady() const;
    void onSources(const QList<take::NdiSourceInfo> &sources);

    QPointer<Engine> m_engine;
    NdiSourceModel *m_sources = nullptr;
    QString m_localMachine;
    bool m_active = false;
};

} // namespace take
