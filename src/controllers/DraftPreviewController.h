#pragma once

#include "DraftMediaTransport.h"
#include "DraftPreview.h"
#include "Engine.h"
#include "PluginDraftFeed.h"

#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <optional>

namespace fourclip {

class InputModel;

// Prévia ao vivo do diálogo "Adicionar input". O QML manda o rascunho a cada mudança (show) e
// chama clear ao fechar, cancelar ou adicionar. Regras:
//   - só um rascunho por vez: o motor tem no máximo uma fonte de prévia;
//   - debounce: o motor só recebe o rascunho depois de `debounceMs` sem mudanças, e só se a
//     fonte mudou (nome, aba e "mandar para o preview" não recriam a prévia);
//   - validação na hora: sem nada escolhido, arquivo inexistente, tipo sem prévia ou motor sem
//     prévia, a fonte anterior é solta e o motor não cria outra (o aviso vai em `problem`);
//   - aparelho já em uso: uma câmera que já é input do projeto não abre segunda sessão; a
//     prévia mostra a miniatura daquele input (Sharing, `sharedInput`);
//   - limpeza garantida: clear e o destrutor soltam a fonte (a câmera desliga);
//   - plugin: o plugin desenha o quadro do rascunho (pedido por `m_feed`, PluginDraftFeed) e o
//     motor o mostra como imagem; enquanto o plugin acompanha o mesmo rascunho, mudar só o nome
//     não refaz o pedido; plugin que não desenha (ou sem PluginDrafts) fica em Unsupported;
//   - controles do vídeo (AddVideo): `media` (DraftMediaTransport) age só na mídia do
//     rascunho, nunca num input do projeto; este controlador diz a ela o que está no motor.
class DraftPreviewController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_MOC_INCLUDE("InputModel.h")

    Q_PROPERTY(fourclip::DraftPreviewController::Status status READ status NOTIFY statusChanged)
    // Aviso do rascunho em Problem (vazio nos outros estados).
    Q_PROPERTY(QString problem READ problem NOTIFY statusChanged)
    Q_PROPERTY(fourclip::DraftPreviewController::Feed feed READ feed NOTIFY statusChanged)
    // Em Sharing: o input do projeto que já usa o aparelho (NoInput nos outros estados).
    Q_PROPERTY(int sharedInput READ sharedInput NOTIFY statusChanged)
    Q_PROPERTY(QString sharedName READ sharedName NOTIFY statusChanged)
    // O rascunho tem linha do tempo (vídeo): o diálogo mostra os controles de reprodução.
    Q_PROPERTY(bool timeline READ timeline NOTIFY statusChanged)
    // Controles do vídeo do rascunho (tocar/pausar, voltar ao início, posição).
    Q_PROPERTY(fourclip::DraftMediaTransport *media READ media CONSTANT)
    // Stream e NDI: valor de InputSignal da prévia (conectando, recebendo, sem sinal); None nos outros.
    Q_PROPERTY(int signalState READ signalState NOTIFY signalStateChanged)

public:
    enum Status {
        Empty,       // nada escolhido (ou diálogo fechado)
        Pending,     // fonte nova a caminho do motor (debounce)
        Showing,     // o motor mostra a prévia (VideoTarget.Draft)
        Problem,     // escolhido, mas não abre: `problem` diz por quê
        Unsupported, // tipo sem prévia ao vivo, ou motor sem prévia
        Sharing,     // aparelho já é o input `sharedInput`: mostra a miniatura dele
    };
    Q_ENUM(Status)

    // DraftPreview::Feed para o QML (escolhe o cabeçalho da prévia).
    enum Feed { CaptureFeed, FileFeed, GeneratedFeed };
    Q_ENUM(Feed)

    static constexpr int DefaultDebounceMs = 300;

    DraftPreviewController(Engine *engine, const InputModel *inputs, QObject *parent = nullptr,
                           int debounceMs = DefaultDebounceMs);
    ~DraftPreviewController() override;

    Status status() const { return m_state.status; }
    QString problem() const { return m_state.problem; }
    Feed feed() const;
    int sharedInput() const { return m_state.sharedInput; }
    QString sharedName() const;
    bool timeline() const;
    int signalState() const { return m_signal; }
    DraftMediaTransport *media() const { return m_media; }

    // Rascunho no formato do InputDraft (o mesmo de App.inputLibrary.add).
    Q_INVOKABLE void show(const QVariantMap &draft);
    Q_INVOKABLE void clear();
    // Refaz a fonte que está na prévia agora ("Recarregar página" do Navegador). Sem prévia na
    // tela (esperando o debounce, sem fonte), nada acontece.
    Q_INVOKABLE void reload();
    // A conversão de `file` (apresentação do Slides) terminou: se é o arquivo do rascunho na
    // prévia, a fonte é refeita com as páginas prontas (antes ficava vazia até trocar de arquivo).
    void refreshFile(const QString &file);

    // Prévia dos rascunhos de plugin (o registro de plugins, criado depois deste controlador).
    // Sem ela, rascunho de plugin fica em Unsupported. Precisa viver mais que este controlador.
    void setPluginDrafts(PluginDrafts *drafts) { m_feed->setDrafts(drafts); }

    // Idioma trocado: refaz o aviso com o rascunho atual.
    void retranslate();
    // O último rascunho recebido, só enquanto a prévia dele está na tela (Showing); nullptr nos
    // outros estados. Para quem age sobre a prévia (interação com a página do Navegador).
    const Input *shownDraft() const;

signals:
    void statusChanged();
    void signalStateChanged();
    // Chegou outro rascunho (show) ou ele saiu (clear), mesmo sem mudar o status.
    void draftChanged();

private:
    struct State
    {
        Status status = Empty;
        QString problem;
        InputId sharedInput = NoInput;
        InputKind::Value kind = InputKind::Camera;
        bool operator==(const State &) const = default;
    };

    void evaluate();
    void holdBack(const State &state);
    void schedule();
    InputId sharedInputFor(const Input &draft) const;
    void pushToEngine();
    void putOnEngine(const Input &source, const Input &shown);
    void requestPluginFrame();
    void showPluginFrame(const QString &imageFile);
    void pluginEnded();
    void dropEngineSource();
    void releaseEngineSource();
    void setState(const State &state);
    void setSignal(int signal);
    State stateWith(Status status, const QString &problem = {}) const;

    QPointer<Engine> m_engine;
    QPointer<const InputModel> m_inputs;
    QTimer m_debounce;
    std::optional<Input> m_draft;   // o último rascunho recebido (sem ele: diálogo fechado)
    std::optional<Input> m_onEngine; // a fonte que o motor mostra agora
    State m_state;
    int m_signal = InputSignal::None;
    DraftMediaTransport *m_media = nullptr; // filho
    PluginDraftFeed *m_feed = nullptr;      // filho: o pedido de quadro ao plugin do rascunho
};

} // namespace fourclip
