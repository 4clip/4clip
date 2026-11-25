#pragma once

#include "Input.h"

#include <QString>
#include <QVariantMap>

namespace fourclip {

// Ponte entre o formulário do QML (um QVariantMap) e o Input do domínio.
//
// Chaves do rascunho:
//   kind (int), name, groups (lista de chaves de aba), slideTitle, slideText,
//   slideLayout ("fullScreen" | "lowerThird", SlideLayouts; ausente = tela cheia),
//   settings (mapa; chaves por tipo, ver Input::settings), sourceLabel (texto para o
//   "detalhe" da grade: nome da câmera, do monitor ou do arquivo),
//   image, placement, audio (mapas), layers, triggers (listas): abas do painel de
//   propriedades, no formato de ImageAdjust, Placement, InputAudio, InputLayer e Trigger;
//   transition (mapa de TransitionSpec; vazio = usa a transição padrão);
//   passphrase (senha do SRT, só quando o operador digitou uma; vira Input::secret) e
//   hasPassphrase (só leitura: o input tem senha guardada; a senha nunca volta ao QML).
namespace InputDraft {

Input toInput(const QVariantMap &draft, InputId id);
QVariantMap fromInput(const Input &input);
// O rascunho traz uma senha nova (ou vazia, para apagar). Sem a chave, editar mantém a atual.
bool changesSecret(const QVariantMap &draft);

// Vazio quando o input pode ser criado; senão, o motivo em português para o operador.
QString validate(const Input &input);
// Como validate, sem a regra do nome: só se a fonte escolhida abre (a prévia do diálogo aparece
// antes de o operador digitar um nome).
QString validateSource(const Input &input);

// Nome padrão quando o operador não digita um: "Câmera 2", "Imagem 1"...
QString defaultName(InputKind::Value kind, int sequence);

} // namespace InputDraft
} // namespace fourclip
