#pragma once

#include "Project.h"

#include <QColor>
#include <QList>
#include <QString>
#include <QStringList>

namespace fourclip {

// Peças comuns dos modelos de preset (src/core/templates): inputs, canais de áudio e roteiro
// com os textos de detalhe já traduzidos. Mídias saem sem arquivo, para o operador escolher.
namespace TemplateParts {

// Aparelho padrão do sistema (câmera ou entrada de som).
inline const QString DefaultDevice = QStringLiteral("default");

// Cores das abas (as mesmas do projeto de exemplo).
inline const QColor TabBlue{0x4F, 0x8B, 0xFF};
inline const QColor TabPurple{0x8B, 0x5C, 0xF6};
inline const QColor TabAmber{0xF5, 0x9E, 0x0B};
inline const QColor TabTeal{0x14, 0xB8, 0xA6};

// Canal pré-roteado ao Master e ao bus A. O bus A começa desligado (AudioBus::active): só passa
// a receber o canal quando o operador o liga em Áudio (retorno, gravação separada).
inline constexpr AudioMixes::Mask MasterAndBusA =
    AudioMixes::Mask(AudioMixes::MasterOnly | AudioMixes::bit(AudioMixes::FirstBus));

// Uma passagem do roteiro: nome do bloco e os inputs, na ordem.
struct RundownBlockPlan
{
    QString name;
    QList<InputId> inputs;
};

// Câmera no aparelho padrão: o modelo abre com imagem no program.
Input systemCamera(InputId id, const QString &name, QStringList groups);
// Câmera sem aparelho: o operador escolhe depois.
Input camera(InputId id, const QString &name, QStringList groups);
Input title(InputId id, const QString &name, SlideContent slide, QStringList groups);
Input lowerThird(InputId id, const QString &name, SlideContent slide, QStringList groups);
Input video(InputId id, const QString &name, QStringList groups);
Input image(InputId id, const QString &name, QStringList groups);
Input slides(InputId id, const QString &name, QStringList groups);

AudioChannel master();
// `device` vazio: canal sem fonte. Só um canal por modelo usa o DefaultDevice, para o mesmo som
// não entrar duas vezes.
AudioChannel microphone(const QString &name, const QString &device, AudioMixes::Mask mixes = AudioMixes::MasterOnly);

// Blocos e itens com ids a partir de 1 e a duração prevista padrão.
Rundown rundown(const QList<RundownBlockPlan> &blocks);

// Põe o program nas saídas externas com esse destino (continuam desligadas). Procura pelo destino,
// não pela posição, para não depender da ordem de OutputSettings::defaultOutputs().
void sendProgramTo(OutputSettings &outputs, OutputDestination::Kind destination);

} // namespace TemplateParts
} // namespace fourclip
