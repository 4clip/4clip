#pragma once

#include "Input.h"
#include "InputSignal.h"

#include <QHash>
#include <QObject>

namespace take {

// Sinal dos inputs Stream no motor simulado, para a tela e os testes manuais sem rede:
//   caller e endereços comuns: Connecting e, logo depois, Live;
//   SRT listener: Connecting por alguns segundos (esperando quem envia) e depois Live;
//   servidor terminado em ".invalid" (domínio reservado): Live e, logo depois, Lost (o sinal cai).
class SimulatedSignals : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    // `id` é o input (ou DraftThumbnailKey para a prévia). Outros tipos: nada.
    void track(int id, const Input &input);
    void forget(int id);
    void clear() { m_generation.clear(); }

signals:
    void changed(int input, int signal);

private:
    void schedule(int id, int delayMs, InputSignal::Value signal);

    QHash<int, int> m_generation; // um track novo cancela os passos agendados do anterior
};

} // namespace take
