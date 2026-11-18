#pragma once

#include "Engine.h"
#include "OutputSettings.h"

#include <QObject>
#include <QPointer>

#include <array>
#include <optional>

namespace take {

// Leva ao motor as saídas externas que ele produz (NDI, SDI, câmera virtual) e guarda o
// estado que ele confirma. Só manda o que mudou: reaplicar a mesma lista não reinicia nada.
class EngineOutputSync : public QObject
{
    Q_OBJECT

public:
    enum class State { Idle, Starting, Live, Failed };
    using Requests = std::array<std::optional<EngineOutputRequest>, ExternalOutputCount>;

    explicit EngineOutputSync(Engine *engine, QObject *parent = nullptr);

    bool supports(OutputDestination::Kind kind) const;
    // O pedido que a saída `slot` faria ao motor (nullopt se o destino não é do motor ou se a
    // fonte não existe nele: multiview, tela preta).
    static std::optional<EngineOutputRequest> requestFor(const ExternalOutput &output, int slot);
    void apply(const Requests &requests);
    State state(int slot) const { return m_states.at(slot); }

signals:
    void stateChanged();

private:
    void onEngineState(int slot, bool active);

    QPointer<Engine> m_engine;
    Requests m_requested;
    std::array<State, ExternalOutputCount> m_states{};
};

} // namespace take
