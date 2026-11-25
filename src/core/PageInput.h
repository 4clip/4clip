#pragma once

#include <QPointF>
#include <QSizeF>
#include <QString>
#include <Qt>

#include <optional>

namespace fourclip {

// Mouse e teclado do operador levados à página de um input Navegador ("Permitir interação",
// mockup AddBrowser). Tipos simples, sem nada do motor: o BrowserInteractionController decide
// quando aceitar e o Engine leva até a página.

// Onde o mouse está: fração (0 a 1) do quadro do input, como ele aparece nas superfícies de
// vídeo (o motor leva até o pixel da página), e as teclas e botões apertados.
struct PagePointer
{
    QPointF position;
    Qt::KeyboardModifiers keys;
    Qt::MouseButtons buttons;

    bool operator==(const PagePointer &) const = default;
};

// Um botão apertado ou solto. `clickCount` 2 é o duplo clique.
struct PageClick
{
    Qt::MouseButton button = Qt::LeftButton;
    bool released = false;
    int clickCount = 1;

    bool operator==(const PageClick &) const = default;
};

// Uma tecla apertada ou solta. `key` é o Qt::Key; `nativeKeyCode` o código da tecla no sistema
// (keyCode do macOS), que o Chromium usa no lugar do Qt::Key; `text` o que ela escreve.
struct PageKey
{
    int key = 0;
    quint32 nativeKeyCode = 0;
    QString text;
    Qt::KeyboardModifiers modifiers;
    bool released = false;

    bool operator==(const PageKey &) const = default;
};

namespace PageInput {

// Ponto do item (prévia, janela Interagir) em fração do quadro, que aparece inteiro no centro do
// item com faixas em volta (`frameAspect` = largura / altura do quadro). Fora do quadro (nas
// faixas, ou fora do item com o botão apertado) sai menor que 0 ou maior que 1. Tamanhos
// inválidos: vazio.
std::optional<QPointF> framePoint(QPointF itemPoint, QSizeF itemSize, double frameAspect);

// O ponto cai no quadro (0 a 1 nos dois eixos) e o mais perto dele no quadro.
bool insideFrame(QPointF framePoint);
QPointF clampToFrame(QPointF framePoint);

// Botões que a página recebe: esquerdo, do meio e direito (os laterais do mouse não).
bool isPageButton(Qt::MouseButton button);

// Código da tecla que a página vê em `event.keyCode` (o "virtual key" do Windows, que o
// Chromium usa em todos os sistemas): letras e números pelo próprio caractere, as teclas de
// edição e navegação pela tabela. 0 para tecla sem código.
int domKeyCode(int qtKey);

} // namespace PageInput
} // namespace fourclip
