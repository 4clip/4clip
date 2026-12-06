#pragma once

#include "Engine.h"
#include "SlideConversion.h"

#include <QElapsedTimer>
#include <QHash>
#include <QObject>
#include <QPointer>
#include <QSize>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

#include <chrono>
#include <functional>

namespace fourclip {

class InputModel;
class SlideConversionRunner;

// Apresentações do PowerPoint, Keynote e Impress (.pptx, .ppt, .key, .odp) no input de Slides.
// Regras:
//   - o preset guarda o arquivo original; a conversão (PDF ou imagens) mora no cache
//     (SlideCache) e sobrevive a fechar o preset e o 4clip: o mesmo arquivo abre na hora;
//   - converte quando o formulário escolhe o arquivo (watch: no "Adicionar input", antes do
//     Adicionar) e quando um input de Slides do projeto aponta para uma apresentação sem
//     conversão em dia: ao abrir o preset, ao adicionar ou ao trocar o arquivo. Se o original
//     mudou, a conversão antiga não vale e é refeita;
//   - uma conversão por vez, em fila, fora da thread da interface (SlideConversionRunner); as
//     imagens das páginas saem prontas no tamanho do quadro (`pageSize`) ainda lá;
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
    // Andamento: slides (ou páginas) prontos de `slidesTotal`; 0 de 0 enquanto o programa não diz.
    Q_PROPERTY(int slidesDone READ slidesDone NOTIFY changed)
    Q_PROPERTY(int slidesTotal READ slidesTotal NOTIFY changed)

public:
    static constexpr std::chrono::minutes DefaultTimeout {3};
    static constexpr QSize DefaultPageSize {1920, 1080};

    struct Parts
    {
        Engine *engine = nullptr;
        InputModel *inputs = nullptr;
        SlideConverters converters;
        std::chrono::milliseconds timeout = DefaultTimeout; // sem sinal de vida do programa
        std::function<QSize()> pageSize; // quadro do programa agora (vazio = DefaultPageSize)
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
    int slidesDone() const { return runningWatched() ? m_slidesDone : 0; }
    int slidesTotal() const { return runningWatched() ? m_slidesTotal : 0; }

signals:
    void changed();
    // A conversão de `file` ficou pronta (os inputs do projeto com ele já foram recriados).
    void converted(const QString &file);

private:
    void enqueue(const QString &file);
    void startNext();
    SlideConversion conversionFor(const QString &file) const;
    void showProgress(int done, int total);
    void finish(const SlideConversion::Result &result);
    void convertProjectInputs();
    void refreshInputsUsing(const QString &file);
    bool runningWatched() const { return !m_watched.isEmpty() && m_running == m_watched; }
    QString messageFor(const QString &file, const SlideConversion::Result &result) const;

    QPointer<Engine> m_engine;
    InputModel *m_inputs = nullptr;
    SlideConversionRunner *m_runner = nullptr;
    std::chrono::milliseconds m_timeout;
    std::function<QSize()> m_pageSize;
    QStringList m_queue;
    QString m_running;
    QString m_program;
    QString m_watched;
    int m_slidesDone = 0;
    int m_slidesTotal = 0;
    QElapsedTimer m_clock; // da conversão em curso, para o log
    QHash<QString, SlideConversion::Result> m_failures;
};

} // namespace fourclip
