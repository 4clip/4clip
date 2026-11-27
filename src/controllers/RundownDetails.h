#pragma once

#include "Rundown.h"

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <functional>

namespace fourclip {

class InputModel;
class RundownModel;

// Ajustes de um item ou de um bloco da Programação (App.rundown.details), para as janelas de
// edição: lê o que está marcado e grava horários, durações e overlays. Valida o texto e os ids
// vindos do QML; as regras de edição são do RundownEditor e quem é dono da programação faz o
// commit. Nada aqui mexe no ar: horários, tempo no ar e overlays valem quando o item vai ao ar.
// Horários: "19:30" (vazio tira). Durações: "4:30", "1:02:00" ou "5" (minutos).
class RundownDetails : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo RundownController")

public:
    using Commit = std::function<void()>;

    RundownDetails(Rundown &rundown, const InputModel *inputs, const RundownModel *model, Commit commit,
                   QObject *parent = nullptr);

    // {itemId, inputId, title, startTime, airLimit, plannedDuration, hasMedia, plannedStart,
    // plannedEnd, overlays: [id por canal]}; vazio se o item não existe.
    Q_INVOKABLE QVariantMap item(int itemId) const;
    // {blockId, name, startTime, endTime, autoAdvance, plannedTime}; vazio se não existe.
    Q_INVOKABLE QVariantMap block(int blockId) const;
    // Inputs que podem entrar como overlay do item: [{id, name}] ("03 · Nome do pregador"), sem
    // o input do próprio item.
    Q_INVOKABLE QVariantList overlayChoices(int itemId) const;

    // false: texto inválido ou id inexistente (nada muda).
    Q_INVOKABLE bool setItemStartTime(int itemId, const QString &text);
    // Vazio ou "0": sem tempo no ar (fica até o operador trocar).
    Q_INVOKABLE bool setItemAirLimit(int itemId, const QString &text);
    // Só para itens sem mídia com duração conhecida (a mídia dita a duração).
    Q_INVOKABLE bool setItemPlannedDuration(int itemId, const QString &text);
    // inputId -1 desliga o canal no item.
    Q_INVOKABLE void setItemOverlay(int itemId, int channel, int inputId);
    Q_INVOKABLE bool setBlockStartTime(int blockId, const QString &text);
    Q_INVOKABLE bool setBlockEndTime(int blockId, const QString &text);

private:
    QVariant modelData(RundownItemId id, int role) const;
    bool applied(bool changed);

    Rundown &m_rundown;
    const InputModel *m_inputs = nullptr;
    const RundownModel *m_model = nullptr;
    Commit m_commit;
};

} // namespace fourclip
