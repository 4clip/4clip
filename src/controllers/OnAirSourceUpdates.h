#pragma once

#include "Engine.h"
#include "InputId.h"

#include <QObject>
#include <QPointer>
#include <QSet>

namespace take {

class InputModel;
class OverlayController;
class SwitcherController;

// Recria a fonte de um input no motor sem cortar o que está no ar. Um input visível agora (no
// program, entrando numa transição, num overlay ou como camada de um desses) não é recriado:
// a Lista que toca não volta ao primeiro item e o vídeo não pisca. Ele fica pendente e é
// recriado, com o que estiver no modelo, assim que sai do ar. Abrir outro projeto esquece
// os pendentes (o motor recebe o projeto inteiro de novo).
class OnAirSourceUpdates : public QObject
{
    Q_OBJECT

public:
    struct Parts
    {
        Engine *engine = nullptr;
        InputModel *inputs = nullptr;
        SwitcherController *switcher = nullptr;
        OverlayController *overlays = nullptr;
    };

    explicit OnAirSourceUpdates(Parts parts, QObject *parent = nullptr);

    // false: fica para quando o input sair do ar; true: recriada agora (ou nada a recriar).
    bool update(InputId input);
    bool isPending(InputId input) const { return m_pending.contains(input); }

private:
    QSet<InputId> visibleNow() const;
    void flush();

    QPointer<Engine> m_engine;
    InputModel *m_inputs = nullptr;
    SwitcherController *m_switcher = nullptr;
    OverlayController *m_overlays = nullptr;
    QSet<InputId> m_pending;
};

} // namespace take
