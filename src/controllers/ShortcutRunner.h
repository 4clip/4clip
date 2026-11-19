#pragma once

#include "Shortcut.h"

#include <QObject>

namespace take {

class InputModel;
class MediaController;
class MultiCorderController;
class OutputController;
class OverlayController;
class PluginActions;
class ReplayController;
class SwitcherController;

// Executa a função de um atalho pelos controladores do switcher. Valida o que o atalho aponta
// (posição na grade, input, canal); parar gravação ou transmissão pede confirmação (sinal).
class ShortcutRunner : public QObject
{
    Q_OBJECT

public:
    struct Parts
    {
        InputModel *inputs = nullptr;
        SwitcherController *switcher = nullptr;
        OverlayController *overlays = nullptr;
        OutputController *output = nullptr;
        MediaController *media = nullptr;
        PluginActions *plugins = nullptr; // opcional
        MultiCorderController *multiCorder = nullptr; // opcional
        ReplayController *replay = nullptr;           // opcional
    };

    explicit ShortcutRunner(Parts parts, QObject *parent = nullptr);

    // false se o atalho não tinha o que fazer (input inexistente, canal inválido...).
    bool run(const Shortcut &shortcut);
    void setPluginActions(PluginActions *plugins) { m_parts.plugins = plugins; }

signals:
    // "recording", "streaming" ou "multiCorder": a interface pergunta antes de parar.
    void stopConfirmationRequested(const QString &output);
    void cheatSheetRequested();

private:
    // Input do atalho: o específico, senão o da posição `number` na grade (1 = primeiro).
    InputId targetInput(const Shortcut &shortcut) const;
    bool runTransition(const QString &name);
    bool runInputAction(const Shortcut &shortcut);
    bool toggleOverlay(const Shortcut &shortcut);
    bool toggleOutput(bool active, const QString &output);
    // → / ←: o input do program (lista, slides ou plugin); se ele não tem itens, o input de
    // plugin que estiver no ar (ex.: letra num overlay por cima da câmera).
    bool stepOnAir(int delta);
    bool runPluginAction(const Shortcut &shortcut);
    bool saveReplay();
    bool toggleMultiCorder();

    Parts m_parts;
};

} // namespace take
