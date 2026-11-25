#pragma once

#include "Engine.h"
#include "InputId.h"
#include "PageInput.h"
#include "VideoTarget.h"

#include <QObject>
#include <QPointer>
#include <QString>
#include <QtQml/qqmlregistration.h>

#include <optional>

namespace fourclip {

class DraftPreviewController;
class InputModel;

// "Permitir interação" do input Navegador (mockup AddBrowser): o operador clica, rola e digita
// na página pela prévia do "Adicionar input" (VideoTarget.Draft) e pelo modo Interagir de um
// input já criado (VideoTarget.Input, janela própria). Regras:
//   - só página de verdade: input Navegador com "Permitir interação" ligado, num motor com
//     páginas (supportsWebPages);
//   - no rascunho, só com a prévia na tela (Showing) e a opção ligada no rascunho;
//   - um input por vez no modo Interagir (`input`); o modo termina sozinho quando o input some,
//     deixa de aceitar (opção desligada) ou outro preset abre, e ao terminar (ou a prévia deixar
//     de aceitar) a página perde o foco e o mouse;
//   - evento de uma superfície que não aceita agora ou de um botão que a página não usa
//     (laterais do mouse) é ignorado; fora do quadro, apertar e rolar são ignorados, o movimento
//     vira "o mouse saiu" e soltar (ou arrastar com o botão apertado) vale na borda do quadro.
// As posições chegam em fração do quadro, mesmo fora dele (PageInput::framePoint, feito pelo
// PageInputArea).
class BrowserInteractionController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // O motor tem páginas de verdade (sem isso a opção não faz nada e o botão Interagir some).
    Q_PROPERTY(bool available READ available CONSTANT)
    // A prévia do "Adicionar input" recebe mouse e teclado agora (selo "CLIQUE PARA INTERAGIR").
    Q_PROPERTY(bool draftInteractive READ draftInteractive NOTIFY draftInteractiveChanged)
    // Input no modo Interagir (NoInput fora dele) e o nome dele, para o título da janela.
    Q_PROPERTY(int input READ input NOTIFY inputChanged)
    Q_PROPERTY(QString inputName READ inputName NOTIFY inputChanged)

public:
    BrowserInteractionController(Engine *engine, const InputModel *inputs, const DraftPreviewController *draft,
                                 QObject *parent = nullptr);

    bool available() const;
    bool draftInteractive() const { return m_draftInteractive; }
    int input() const { return m_input; }
    QString inputName() const { return m_inputName; }

    // O input aceita interação agora (o botão Interagir das propriedades).
    Q_INVOKABLE bool canInteract(int inputId) const;
    // Entra no modo Interagir com o input; false (e nada muda) se ele não aceita.
    Q_INVOKABLE bool begin(int inputId);
    Q_INVOKABLE void end();

    // Mouse e teclado de uma superfície (VideoTarget.Draft ou VideoTarget.Input do modo Interagir).
    void move(VideoTarget::Value surface, const PagePointer &pointer);
    void leave(VideoTarget::Value surface);
    void click(VideoTarget::Value surface, const PagePointer &pointer, const PageClick &click);
    void wheel(VideoTarget::Value surface, const PagePointer &pointer, QPoint delta);
    void key(VideoTarget::Value surface, const PageKey &key);
    void focus(VideoTarget::Value surface, bool focused);

signals:
    void draftInteractiveChanged();
    void inputChanged();

private:
    std::optional<DisplayTarget> pageFor(VideoTarget::Value surface) const;
    std::optional<DisplayTarget> pageAt(VideoTarget::Value surface, const PagePointer &pointer) const;
    QString nameOf(InputId inputId) const;
    void revalidate();
    void refreshDraft();

    QPointer<Engine> m_engine;
    QPointer<const InputModel> m_inputs;
    QPointer<const DraftPreviewController> m_draft;
    InputId m_input = NoInput;
    QString m_inputName;
    bool m_draftInteractive = false;
};

} // namespace fourclip
