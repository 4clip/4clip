#pragma once

#include <QObject>
#include <QPointer>

namespace take {

class ExternalOutputController;
class OutputController;

// Diz se algo do Take chega ao público agora: gravação, transmissão, telão ou uma saída externa
// ligada. É o que trava a troca do formato de vídeo (a imagem piscaria) e o que faz o Take
// perguntar antes de fechar (o arquivo ou a transmissão seriam cortados).
class OnAirWatch : public QObject
{
    Q_OBJECT

public:
    // externalOutputs pode faltar (testes só de gravação e transmissão).
    OnAirWatch(OutputController *output, ExternalOutputController *externalOutputs, QObject *parent = nullptr);

    bool onAir() const { return m_onAir; }

signals:
    // Só quando o valor muda.
    void onAirChanged(bool onAir);

private:
    void watch();
    void refresh();
    bool computeOnAir() const;
    bool anyExternalOutputActive() const;

    QPointer<OutputController> m_output;
    QPointer<ExternalOutputController> m_externalOutputs;
    bool m_onAir = false;
};

} // namespace take
