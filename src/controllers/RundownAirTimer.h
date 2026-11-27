#pragma once

#include "Rundown.h"

#include <QObject>
#include <QTimer>

namespace fourclip {

// Tempo no ar de um item da Programação ("fica no ar 5 min"): conta a partir de quando o item
// vai ao ar e avisa com `expired` quando o tempo acaba. Quem decide o que fazer é o
// RundownController (o próximo item vai ao ar). Item sem tempo no ar: nada conta.
// `follow` é para o ar de verdade (o item entrou ou saiu do ar); `adopt` é para edição e
// abertura de preset: só lembra o item no ar, nunca começa a contar (editar não mexe no ar).
class RundownAirTimer : public QObject
{
    Q_OBJECT

public:
    explicit RundownAirTimer(QObject *parent = nullptr);

    // O item no ar agora (nullptr: nenhum). Item novo com tempo no ar: começa a contar.
    void follow(const RundownItem *item);
    // Lembra o item no ar sem contar; outro item: para de contar.
    void adopt(const RundownItem *item);
    bool counting() const { return m_timer.isActive(); }
    RundownItemId item() const { return m_item; }

signals:
    void expired(fourclip::RundownItemId item);

private:
    RundownItemId m_item = NoRundownItem;
    QTimer m_timer;
};

} // namespace fourclip
