#pragma once

#include "Engine.h"
#include "SlideConversion.h"

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

#include <chrono>

namespace fourclip {

class InputModel;
class SlideConversionRunner;

// Apresentações do PowerPoint, Keynote e Impress (.pptx, .ppt, .key, .odp) no input de Slides.
// Regras:
//   - o preset guarda o arquivo original; o PDF convertido mora no cache (SlidePdfCache);
//   - converte quando o formulário escolhe o arquivo (watch) e quando um input de Slides do
//     projeto aponta para uma apresentação sem PDF em dia: ao abrir o preset, ao adicionar ou
//     ao trocar o arquivo. Se o original mudou, o PDF antigo não vale e a conversão é refeita;
//   - uma conversão por vez, em fila, fora da thread da interface (SlideConversionRunner);
//   - terminada a conversão, a fonte de cada input que usa o arquivo é recriada no motor. Ela
//     estava vazia (sem páginas) até ali, então recriar não corta nada no ar;
//   - falha fica guardada por arquivo e não é tentada de novo sozinha até o próximo preset
//     aberto ou um "Tentar de novo" (retry); cancelar não conta como falha.
// As propriedades descrevem o arquivo que o formulário acompanha.
class SlideConversionController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    Q_PROPERTY(QString filePatterns READ filePatterns CONSTANT)
    Q_PROPERTY(bool converting READ converting NOTIFY changed)
    Q_PROPERTY(QString program READ program NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(int pages READ pages NOTIFY changed)

public:
    static constexpr std::chrono::minutes DefaultTimeout {3};

    struct Parts
    {
        Engine *engine = nullptr;
        InputModel *inputs = nullptr;
        SlideConverters converters;
        std::chrono::milliseconds timeout = DefaultTimeout;
    };

    explicit SlideConversionController(Parts parts, QObject *parent = nullptr);

    // "*.pdf *.pptx …" para o seletor de arquivo.
    QString filePatterns() const;
    // Tipo que o input de Slides abre (PDF ou apresentação).
    Q_INVOKABLE bool accepts(const QString &file) const;

    // O formulário passou a mostrar `file` (vazio = nenhum): converte se precisa.
    Q_INVOKABLE void watch(const QString &file);
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void retry();
    // O texto do erro muda com o idioma.
    void retranslate() { emit changed(); }

    bool converting() const;
    // Programa convertendo o arquivo acompanhado agora ("Keynote"); vazio antes de começar.
    QString program() const { return converting() ? m_program : QString(); }
    QString error() const;
    int pages() const;

signals:
    void changed();

private:
    void enqueue(const QString &file);
    void startNext();
    void finish(const SlideConversion::Result &result);
    void convertProjectInputs();
    void refreshInputsUsing(const QString &file);
    QString messageFor(const QString &file, const SlideConversion::Result &result) const;

    QPointer<Engine> m_engine;
    InputModel *m_inputs = nullptr;
    SlideConversionRunner *m_runner = nullptr;
    std::chrono::milliseconds m_timeout;
    QStringList m_queue;
    QString m_running;
    QString m_program;
    QString m_watched;
    QHash<QString, SlideConversion::Result> m_failures;
};

} // namespace fourclip
