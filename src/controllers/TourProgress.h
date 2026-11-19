#pragma once

#include "InputId.h"
#include "InputKind.h"
#include "TourSteps.h"

#include <QObject>
#include <QPointer>
#include <QSet>

namespace take {

class InputModel;
class OverlayController;
class SwitcherController;

// O que o operador já fez no tour, lido dos sinais reais dos modelos e do switcher: câmera e
// título adicionados, câmera no preview, câmera no program, título no overlay 1. Uma ação feita
// fica feita (voltar não desfaz), e pode vir antes do passo dela (o tour pula o passo depois).
class TourProgress : public QObject
{
    Q_OBJECT

public:
    struct Parts
    {
        const InputModel *inputs = nullptr;
        const SwitcherController *switcher = nullptr;
        const OverlayController *overlays = nullptr;
    };

    explicit TourProgress(Parts parts, QObject *parent = nullptr);

    // Começa do zero (o preset de treino acabou de abrir) e passa a acompanhar.
    void begin();
    // Para de acompanhar (o tour acabou e outro preset vai abrir).
    void stop();
    bool done(TourSteps::Step step) const { return m_done.contains(int(step)); }

signals:
    // Ação feita agora (as implícitas vêm antes, cada uma no seu sinal).
    void accomplished(int step); // TourSteps::Step

private:
    void watch();
    void check();
    void mark(TourSteps::Step step);
    bool holds(TourSteps::Step step) const;
    bool isKind(InputId input, InputKind::Value kind) const;

    Parts m_parts;
    QSet<int> m_done; // TourSteps::Step
    bool m_tracking = false;
};

} // namespace take
