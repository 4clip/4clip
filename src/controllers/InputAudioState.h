#pragma once

#include "InputId.h"
#include "InputSound.h"

#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class InputAudioModel;
class InputMeterFeed;
class InputModel;
class OverlayController;
class SwitcherController;

// O "som no ar" de cada input (InputSound::state), calculado num lugar só a partir do program,
// dos overlays, do mudo, do volume e do modo de cada input e do medidor do motor. Mantém as
// faixas de input do mixer (InputAudioModel) e o resumo do cabeçalho ("2 no ar").
class InputAudioState : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_MOC_INCLUDE("InputAudioModel.h")

    Q_PROPERTY(fourclip::InputAudioModel *strips READ strips CONSTANT)
    Q_PROPERTY(int onAirCount READ onAirCount NOTIFY summaryChanged)
    // Nomes do que está no ar, para o tooltip do contador ("Mesa de som, Abertura").
    Q_PROPERTY(QStringList onAirNames READ onAirNames NOTIFY summaryChanged)
    // Quantos soam sem o vídeo no program (o caso perigoso: contador em vermelho).
    Q_PROPERTY(int offScreenCount READ offScreenCount NOTIFY summaryChanged)

public:
    struct Parts
    {
        const InputModel *inputs = nullptr;
        const SwitcherController *switcher = nullptr;
        const OverlayController *overlays = nullptr;
        InputMeterFeed *meters = nullptr;
    };

    explicit InputAudioState(Parts parts, QObject *parent = nullptr);

    InputAudioModel *strips() const { return m_strips; }
    int onAirCount() const { return int(m_onAir.size()); }
    QStringList onAirNames() const { return m_onAir; }
    int offScreenCount() const { return m_offScreen; }

    InputSound::State state(InputId input) const;
    bool isOffScreen(InputId input) const;

signals:
    void summaryChanged();
    // O estado de algum input mudou (cartões, API).
    void statesChanged();

private:
    void requestMeters();
    void refresh();
    InputSound::Context contextOf(InputId input) const;
    bool inOverlay(InputId input) const;

    QPointer<const InputModel> m_inputs;
    QPointer<const SwitcherController> m_switcher;
    QPointer<const OverlayController> m_overlays;
    QPointer<InputMeterFeed> m_meters;
    InputAudioModel *m_strips;
    QStringList m_onAir;
    int m_offScreen = 0;
    QList<int> m_states; // estado e "fora do program" de cada faixa, para avisar só quando mudam
};

} // namespace fourclip
