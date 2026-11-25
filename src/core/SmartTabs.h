#pragma once

#include "Input.h"
#include "InputKind.h"

#include <QColor>
#include <QList>
#include <QString>

namespace fourclip {

// Abas inteligentes (TabsManage: "Agrupar automaticamente por tipo"): abas que o 4clip monta
// sozinho pelo tipo de input e que aparecem depois das abas do operador. Não ficam nos
// inputs (Input::groups): a chave delas, "smart:<categoria>", só filtra a grade.
// Tipo de input novo: escolha a categoria dele em categoryOf().
namespace SmartTabs {

// Valores novos no fim: a ordem é a das abas na tela.
enum class Category {
    Cameras, // câmeras, captura de tela, NDI, Stream
    Media,   // vídeo, imagem, lista
    Church,  // slides, título, navegador e os plugins (Hinário, Bíblia)
};

QList<Category> all();
Category categoryOf(InputKind::Value kind);

// "smart:cameras". Chaves de aba do operador nunca começam com "smart:" (GroupsController
// cria "aba-…"), e um preset que trouxesse uma assim só a veria filtrar por tipo.
QString keyOf(Category category);
bool isSmartKey(const QString &key);
// O input de tipo `kind` aparece na aba inteligente `key`? false se a chave não é de uma.
bool matches(const QString &key, InputKind::Value kind);

QString label(Category category); // traduzido: "Câmeras", "Mídia", "Igreja"
QColor color(Category category);

// As abas que aparecem: só as categorias com algum input, na ordem de Category.
QList<Category> visible(const QList<Input> &inputs);
int countIn(Category category, const QList<Input> &inputs);

} // namespace SmartTabs
} // namespace fourclip
