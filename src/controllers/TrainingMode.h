#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

// Modo treino (tour do primeiro evento): enquanto ligado, nada do 4clip chega ao público nem
// sai do computador. Gravar, transmitir, MultiCorder, replay, telão e saídas externas recusam
// ligar, o preset de treino não é salvo e os webhooks não são enviados. Cada controlador
// consulta este objeto na hora de ligar a saída dele (a regra fica no C++; o QML só lê
// `active` para desligar os botões). Toda recusa sai por `refused`, um aviso só para todas.
class TrainingMode : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    Q_PROPERTY(bool active READ active NOTIFY activeChanged)

public:
    using QObject::QObject;

    bool active() const { return m_active; }
    void setActive(bool on);

    // Motivo mostrado quando uma saída recusa ligar.
    static QString refusal();
    // Pedido de ligar uma saída (ou salvar): com o modo ligado, emite `refused` e devolve true.
    bool refuses();

signals:
    void activeChanged(bool active);
    void refused(const QString &message);

private:
    bool m_active = false;
};

// Ponteiro opcional: sem modo treino (testes antigos), nada é bloqueado.
inline bool inTraining(const TrainingMode *mode)
{
    return mode && mode->active();
}

// O mesmo, recusando o pedido (o aviso sai pelo `refused` do modo).
inline bool refusedByTraining(TrainingMode *mode)
{
    return mode && mode->refuses();
}

} // namespace fourclip
