#pragma once

#include "Engine.h"
#include "OutputSettings.h"

#include <QObject>
#include <QPointer>
#include <QString>

#include <array>
#include <optional>

namespace fourclip {

// Leva ao motor as saídas externas que ele produz (NDI, SDI, câmera virtual) e guarda o
// estado que ele confirma. Só manda o que mudou: reaplicar a mesma lista não reinicia nada.
class EngineOutputSync : public QObject
{
    Q_OBJECT

public:
    enum class State { Idle, Starting, Live, Failed };
    using Requests = std::array<std::optional<EngineOutputRequest>, ExternalOutputCount>;

    // `localMachine`: como o NDI chama este computador (NdiMachineName), para displayName.
    EngineOutputSync(Engine *engine, const QString &localMachine, QObject *parent = nullptr);

    bool supports(OutputDestination::Kind kind) const;
    // O pedido que a saída `slot` faria ao motor (nullopt se o destino não é do motor ou se a
    // fonte não existe nele: multiview, tela preta).
    static std::optional<EngineOutputRequest> requestFor(const ExternalOutput &output, int slot);
    // Como a saída aparece para os outros, já com o nome do computador que o NDI acrescenta
    // ("ESTUDIO (4clip 3)"); vazio quando ela não faria pedido ao motor.
    QString displayName(const ExternalOutput &output, int slot) const;
    // Por que o motor não faz o destino `kind`: "" (faz, ou não é destino do motor),
    // "ndiMissing" (sem runtime do NDI), "ndiIncomplete" (runtime que não serve) ou "engine"
    // (o motor não tem o recurso). O QML transforma a chave em texto.
    QString unavailableReason(OutputDestination::Kind kind) const;
    void apply(const Requests &requests);
    State state(int slot) const { return m_states.at(slot); }

signals:
    void stateChanged();

private:
    void onEngineState(int slot, bool active);

    QPointer<Engine> m_engine;
    QString m_localMachine;
    Requests m_requested;
    std::array<State, ExternalOutputCount> m_states{};
};

} // namespace fourclip
