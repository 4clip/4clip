#pragma once

#include "InputKind.h"

#include <QList>
#include <QString>

namespace fourclip {

// Tipos de input oferecidos no diálogo "Adicionar input", na ordem do trilho do mockup,
// com a categoria e, quando ainda não dá para usar, o motivo para o operador.
struct InputKindInfo
{
    InputKind::Value kind;
    QString category;          // "Câmeras e captura", "Mídia"...
    QString unavailableReason; // vazio = disponível
};

namespace InputCatalog {

QList<InputKindInfo> all();
InputKindInfo info(InputKind::Value kind);
bool isAvailable(InputKind::Value kind);

} // namespace InputCatalog
} // namespace fourclip
