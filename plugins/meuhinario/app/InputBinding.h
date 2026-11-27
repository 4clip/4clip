#pragma once

#include "Presentation.h"

#include <QString>
#include <QVariantMap>

namespace fourclip::meuhinario {

// O que um input Hinário guarda no preset (PluginHost::setInputState):
//   setting       id da configuração de apresentação da conta (0 = a padrão)
//   presentation  qual apresentação ele mostra ("main" = a de todos os inputs Hinário)
//   show          estado da apresentação (Presentation::toMap), repetido em cada input dela
//   firstHymn     hino escolhido no "Adicionar input" (só até o plugin aplicar)
//   firstVerse    Presentation::verse da primeira tela do primeiro hino (só até o plugin aplicar)
//   transparentBackground  fundo transparente: sem a cor e com o preto da imagem como
//                 transparência (RenderOptions::transparentBackground), para ir por cima da câmera
struct InputBinding
{
    static inline const QString MainPresentation = QStringLiteral("main");

    int settingId = 0;
    QString presentation = MainPresentation;
    QVariantMap show;
    int firstHymn = 0;
    int firstVerse = 0;
    bool transparentBackground = false;

    static InputBinding fromState(const QVariantMap &state);
    QVariantMap toState(const Presentation &current) const;
};

} // namespace fourclip::meuhinario
