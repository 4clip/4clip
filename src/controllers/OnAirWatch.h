#pragma once

#include <QObject>
#include <QPointer>

namespace fourclip {

class ExternalOutputController;
class MultiCorderController;
class OutputController;

// Diz se algo do 4clip chega ao público agora: gravação, transmissão, telão, uma saída externa
// ligada ou o MultiCorder. É o que faz o 4clip perguntar antes de fechar (o arquivo ou a
// transmissão seriam cortados) e o que trava o formato de vídeo. O replay não conta: o trecho
// guardado na memória não é um arquivo em andamento, e o motor troca o formato parando e
// religando o replay (perde só os segundos guardados).
class OnAirWatch : public QObject
{
    Q_OBJECT

public:
    // externalOutputs pode faltar (testes só de gravação e transmissão).
    OnAirWatch(OutputController *output, ExternalOutputController *externalOutputs, QObject *parent = nullptr);

    // MultiCorder (criado depois do App montar as saídas).
    void watchMultiCorder(MultiCorderController *multiCorder);

    bool onAir() const { return m_onAir; }
    // Hoje igual a onAir; fica separado porque são perguntas diferentes (fechar x trocar o vídeo).
    bool videoLocked() const { return m_onAir; }

signals:
    // Só quando o valor muda.
    void onAirChanged(bool onAir);
    void videoLockedChanged(bool locked);

private:
    void watch();
    void refresh();
    bool computeOnAir() const;
    bool anyExternalOutputActive() const;

    QPointer<OutputController> m_output;
    QPointer<ExternalOutputController> m_externalOutputs;
    QPointer<MultiCorderController> m_multiCorder;
    bool m_onAir = false;
};

} // namespace fourclip
