#pragma once

#include "Input.h"
#include "InputSignal.h"
#include "StreamSource.h"

#include <QHash>
#include <QObject>

namespace fourclip {

// Sinal dos inputs Stream no motor simulado, para a tela e os testes manuais sem rede:
//   caller e endereços comuns: Connecting e, logo depois, Live;
//   SRT listener: Connecting por alguns segundos (esperando quem envia) e depois Live;
//   servidor terminado em ".invalid" (domínio reservado): Live e, logo depois, Lost (o sinal cai);
//   porta de escuta ocupada por outro programa (de verdade, ListenerPortProbe): Connecting e, se
//   continuar ocupada na conferência seguinte, PortInUse, como no ObsEngine; confere a cada
//   ListenerPortProbe::RetryMs até ela ficar livre e então segue como listener;
//   "Escutar em" com um endereço que não é deste computador: o mesmo, com AddressMissing.
class SimulatedSignals : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    // `id` é o input (ou DraftThumbnailKey para a prévia). Outros tipos: nada.
    void track(int id, const Input &input);
    void forget(int id);
    void clear()
    {
        m_generation.clear();
        m_reported.clear();
    }

signals:
    void changed(int input, int signal);

private:
    void connectTo(int id, const StreamSource &source);
    void waitForPort(int id, const StreamSource &source);
    void checkPortLater(int id, const StreamSource &source);
    void schedule(int id, int delayMs, InputSignal::Value signal);
    bool isCurrent(int id, int generation) const;
    void report(int id, InputSignal::Value signal);

    QHash<int, int> m_generation; // um track novo cancela os passos agendados do anterior
    QHash<int, InputSignal::Value> m_reported; // o último avisado
};

} // namespace fourclip
