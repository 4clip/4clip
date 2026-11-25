#pragma once

#include "InputId.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QObject>

namespace fourclip {

class ApiState;
class InputModel;
class SwitcherController;

// Eventos de webhook do switcher (input.program, input.preview, input.added, input.removed,
// overlay.on, overlay.off), traduzidos dos eventos do ApiState: a detecção de mudança é a
// mesma da API, aqui só se compara o id (renomear um input não é "entrou no ar"). A transição
// do input.program (nome e duração) vem do SwitcherController.
class SwitcherWebhookEvents : public QObject
{
    Q_OBJECT

public:
    SwitcherWebhookEvents(
        ApiState *state, InputModel *inputs, const SwitcherController *switcher, QObject *parent = nullptr);

    // Abrir um projeto troca todos os inputs de uma vez: nada sai até resume(), que
    // relê o estado sem emitir.
    void pause() { m_paused = true; }
    void resume();

signals:
    void occurred(const QString &event, const QJsonObject &data);

private:
    void onStateEvent(const QString &name, const QJsonObject &data);
    void onProgram(InputId current);
    void onPreview(InputId current);
    void onOverlays(const QJsonArray &overlays);
    void onInputs(const QJsonArray &inputs);
    void rememberInputs(const QJsonArray &inputs);
    // Do modelo; se o input já saiu, como ele era no último evento "inputs".
    QJsonValue describe(InputId id) const;
    QJsonObject programData(InputId current, InputId previous) const;

    ApiState *m_state = nullptr;
    InputModel *m_inputs = nullptr;
    const SwitcherController *m_switcher = nullptr;
    bool m_paused = false;
    InputId m_program = NoInput;
    InputId m_preview = NoInput;
    QList<InputId> m_overlays;
    QHash<InputId, QJsonObject> m_known;
};

} // namespace fourclip
