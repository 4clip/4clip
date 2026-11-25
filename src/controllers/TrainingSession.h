#pragma once

#include "Project.h"

#include <QObject>
#include <QPointer>
#include <QString>

#include <functional>

namespace fourclip {

class PresetsController;
class TrainingMode;

// Entra e sai do modo treino: guarda o projeto aberto (e o arquivo dele), liga o TrainingMode
// e abre o preset de treino só na memória; ao sair, desliga o modo e devolve o projeto como
// estava (alterações ainda não salvas inclusas), sem tocar em arquivo nem nos recentes.
class TrainingSession : public QObject
{
    Q_OBJECT

public:
    struct Parts
    {
        PresetsController *presets = nullptr;
        TrainingMode *mode = nullptr;
        std::function<Project()> snapshot; // o projeto aberto agora
        std::function<bool()> onAir;       // OnAirWatch: gravação, transmissão, telão...
        // Opcional: troca nome e descrição do projeto aberto (retranslate do preset de treino).
        std::function<void(const QString &name, const QString &description)> rename;
    };

    explicit TrainingSession(Parts parts, QObject *parent = nullptr);

    bool active() const { return m_active; }
    // Recusa (sinal refused) com algo no ar: o projeto aberto sairia do ar. Antes de trocar,
    // salva o preset aberto se ele tem arquivo e o salvamento automático está ligado: fechar o
    // 4clip no meio do tour não perde o que ainda não tinha sido salvo.
    bool begin();
    // Volta ao projeto de antes. Devolve se ele tinha arquivo (sem arquivo, a tela de presets).
    bool end();
    // Outro preset foi aberto no meio do treino: ele fica, só o modo treino desliga.
    void abandon();
    // O idioma mudou: o preset de treino aberto ganha o nome no idioma novo.
    void retranslate();

signals:
    void refused(const QString &message);

private:
    Parts m_parts;
    Project m_previous;
    QString m_previousPath;
    bool m_active = false;
};

} // namespace fourclip
