#pragma once

#include "Project.h"

#include <QString>

namespace fourclip {

// Preset de treino do tour do primeiro evento: vazio (o operador adiciona a câmera e o título
// no tour), só com o Master, nada ligado (replay, saídas). Fica só na memória.
Project makeTrainingProject();

// Nome e descrição do preset de treino no idioma atual (o idioma muda ao vivo).
QString trainingProjectName();
QString trainingProjectDescription();

} // namespace fourclip
