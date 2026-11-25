#pragma once

#include "MultiCorderController.h"
#include "OutputController.h"
#include "RecordingController.h"
#include "ReplayController.h"
#include "StreamingController.h"

#include <QObject>
#include <QPointer>
#include <QString>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

// Quem usa cada bus (A–E) fora do mixer: os destinos de transmissão e a gravação que escolheram
// a mixagem dele. Também guarda a regra de não desligar um bus que leva o som de uma saída no
// ar: o encoder continuaria lendo a mixagem, agora sem canais (saída calada). A trava vale pela
// mixagem que foi ao ar na partida de cada saída, não pela escolha atual.
class BusOutputUse : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // [{letter, mix, streaming, recording}] dos buses A–E, na ordem: streaming quando um destino
    // ligado escolheu o bus, recording quando a gravação o escolheu (a escolha, mesmo com o bus
    // desligado: a tela mostra "Desligado" nesse caso).
    Q_PROPERTY(QVariantList busUse READ busUse NOTIFY changed)

public:
    struct Parts
    {
        StreamingController *streaming = nullptr;
        RecordingController *recording = nullptr;
        OutputController *output = nullptr;
        MultiCorderController *multiCorder = nullptr;
        ReplayController *replay = nullptr;
    };

    explicit BusOutputUse(const Parts &parts, QObject *parent = nullptr);

    QVariantList busUse() const { return m_busUse; }
    // Vazio se o bus `mix` pode ser desligado agora; senão, o motivo para o operador.
    QString deactivationRefusal(int mix) const;

signals:
    void changed();

private:
    void refresh();
    QVariantList computeUse() const;
    bool streamingChose(int mix) const;
    bool recordingChose(int mix) const;
    bool streamingOnAirUses(int mix) const;
    bool recordingOnAirUses(int mix) const;

    QPointer<StreamingController> m_streaming;
    QPointer<RecordingController> m_recording;
    QPointer<OutputController> m_output;
    QPointer<MultiCorderController> m_multiCorder;
    QPointer<ReplayController> m_replay;
    QVariantList m_busUse;
};

} // namespace fourclip
