#pragma once

#include "InputKind.h"
#include "TourSteps.h"

#include <QObject>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

// O que o diálogo "Adicionar input" destaca em cada passo do tour, pela ordem em que o operador
// preenche o formulário: o tipo no trilho, a fonte (câmera, texto do título), o nome e, por fim,
// "Adicionar input". Funções puras, como TourSteps. Os passos com diálogo e o tipo que cada um
// pede vêm de TourSteps::suggestedKind (uma tabela só). O QML lê `TourDialogGuide.ChooseKind`...
// e só liga a dica ao controle e ao texto.
namespace TourDialogGuide {
Q_NAMESPACE
QML_ELEMENT

enum Hint { NoHint, ChooseKind, FillSource, NameInput, Confirm };
Q_ENUM_NS(Hint)

// A dica e o tipo que o passo pede (para ChooseKind e para os textos). No QML: `tourGuide`.
struct Guide
{
    Q_GADGET
    QML_VALUE_TYPE(tourGuide)
    Q_PROPERTY(fourclip::TourDialogGuide::Hint hint MEMBER hint)
    Q_PROPERTY(fourclip::InputKind::Value kind MEMBER kind)

public:
    Hint hint = NoHint;
    InputKind::Value kind = InputKind::Camera;
};

// Passo sem diálogo (ou inválido): NoHint. Sem câmera ligada, o passo da câmera pede a captura
// de tela.
Guide forAddInput(TourSteps::Step step, const QVariantMap &draft, TourSteps::Cameras cameras);

} // namespace TourDialogGuide
} // namespace fourclip
