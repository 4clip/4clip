#pragma once

#include "AudioChannel.h"
#include "AudioMixes.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class AudioModel;
class AudioSettingsController;
class Engine;

// Roteamento dos canais do mixer para o Master e os buses A–E (o "Enviar para" de cada canal).
// O canal guarda o que o operador marcou; ao motor vai só o que vale agora: o Master e os buses
// ativos. Desligar um bus tira ele de todos os canais no motor sem apagar as marcas, e ligá-lo
// de novo as devolve. Também conta quem usa cada bus (coluna Uso da tabela de buses).
class AudioRouting : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // [{letter, channels, headphones}] dos buses A–E: canais roteados (sem contar o Master, que
    // não tem fonte) e se os fones ouvem o bus.
    Q_PROPERTY(QVariantList busUsage READ busUsage NOTIFY usageChanged)

public:
    AudioRouting(Engine *engine, AudioModel *channels, AudioSettingsController *settings, QObject *parent = nullptr);

    // Projeto aberto (depois de Engine::loadProject): manda ao motor o que vale de cada canal.
    void reset();

    QVariantList busUsage() const { return m_usage; }

    // Liga ou desliga o envio do canal `row` à mixagem `mix`. Devolve o motivo da recusa (vazio
    // se valeu): o Master não tem roteamento e bus desligado não recebe canal.
    QString setRouted(int row, int mix, bool on);
    // Para a tela e a API: "M" ou "A".."E".
    Q_INVOKABLE void toggle(int row, const QString &letter);
    // "Só Master para todos": tira os canais de todos os buses e garante o Master.
    Q_INVOKABLE void masterOnlyForAll();

signals:
    void usageChanged();

private:
    AudioMixes::Mask effective(int row) const;
    void sendAll();
    void send(int row);
    void forgetRemoved();
    void updateUsage();
    int routedChannels(int mix) const;

    QPointer<Engine> m_engine;
    QPointer<AudioModel> m_channels;
    QPointer<AudioSettingsController> m_settings;
    QHash<AudioChannelId, int> m_sent; // o último roteamento mandado por canal (sem chave: nada ainda)
    QVariantList m_usage;
};

} // namespace fourclip
