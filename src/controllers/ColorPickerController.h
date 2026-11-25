#pragma once

#include "InputId.h"

#include <QImage>
#include <QObject>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class Engine;
class InputModel;

// Conta-gotas do chroma key (App.colorPicker), na aba Imagem das propriedades. Com o chroma
// ligado a miniatura já não tem o verde, então o operador escolhe a cor num quadro cru:
//  - open(input) pede ao motor um quadro do input sem os filtros da aba Imagem;
//  - o quadro chega e fica parado na tela; pick(x, y) devolve a cor média em volta do ponto
//    por `picked` (quem aplica é a aba, no rascunho das propriedades);
//  - resposta de um pedido antigo (outro input, ou depois de fechar) é ignorada;
//  - quadro vazio (input sumiu, sem vídeo) vira `failed`.
class ColorPickerController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_PROPERTY(bool available READ available CONSTANT)
    Q_PROPERTY(int inputId READ inputId NOTIFY stateChanged)
    Q_PROPERTY(bool waiting READ waiting NOTIFY stateChanged)
    Q_PROPERTY(bool failed READ failed NOTIFY stateChanged)
    Q_PROPERTY(bool hasFrame READ hasFrame NOTIFY frameChanged)

public:
    ColorPickerController(Engine *engine, const InputModel *inputs, QObject *parent = nullptr);

    // O motor entrega quadros crus (a libobs e o simulado; os testes escolhem).
    bool available() const;
    InputId inputId() const { return m_input; }
    bool waiting() const { return m_waiting; }
    bool failed() const { return m_failed; }
    bool hasFrame() const { return !m_frame.isNull(); }
    const QImage &frame() const { return m_frame; }

    Q_INVOKABLE void open(int inputId);
    // Ponto em fração do quadro (0 a 1). Sem quadro ou fora dele: nada.
    Q_INVOKABLE void pick(double x, double y);
    Q_INVOKABLE void close();

signals:
    void stateChanged();
    void frameChanged();
    // `color` em "#RRGGBB".
    void picked(int inputId, const QString &color);

private:
    void onFrame(int input, const QImage &image);
    void setFrame(const QImage &image);

    QPointer<Engine> m_engine;
    const InputModel *m_inputs = nullptr;
    InputId m_input = NoInput;
    bool m_waiting = false;
    bool m_failed = false;
    QImage m_frame;
};

} // namespace fourclip
