#pragma once

#include "BibleEvents.h"
#include "BibleReading.h"
#include "InputId.h"
#include "PassageQueueModel.h"
#include "ReadingBindings.h"
#include "ReadingOutput.h"
#include "ReadingView.h"
#include "VerseListModel.h"

#include <QObject>
#include <QVariantMap>

namespace fourclip::plugin {
class PluginHost;
}

namespace fourclip::biblia {

class BibleStore;
class LoadedVersions;

// A leitura do preset e os inputs Bíblia que a mostram. Uma leitura só, compartilhada por todos
// os inputs Bíblia (telão e câmera andam juntos, cada um com o seu visual). Cada mudança grava o
// estado em todos eles (preset), redesenha os quadros, publica bible.changed quando muda de
// passagem ou de versículo (BibleEvents) e o "bible" do state da API (BibleState).
// Os invocáveis validam tudo o que vem do QML; "Apresentar agora" abre e mostra, sem cortar.
class ReadingHub : public QObject
{
    Q_OBJECT
    // Muda a cada alteração: o QML relê inputView/current quando ela muda.
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    Q_PROPERTY(fourclip::biblia::PassageQueueModel *queue READ queue CONSTANT)
    // Versículos da passagem da leitura, todos na faixa, com o atual marcado (aba do input).
    Q_PROPERTY(fourclip::biblia::VerseListModel *verses READ verses CONSTANT)
    // Há input Bíblia no preset (sem ele, apresentar e pôr na fila são recusados).
    Q_PROPERTY(bool hasInputs READ hasInputs NOTIFY changed)
    // {reference, abbreviation, visible, screen, screens, available} da passagem atual, nas telas
    // do input das ações sem input; vazio sem passagem.
    Q_PROPERTY(QVariantMap current READ current NOTIFY changed)
    Q_PROPERTY(bool windowOpen READ windowOpen WRITE setWindowOpen NOTIFY windowOpenChanged)

public:
    ReadingHub(plugin::PluginHost *host, LoadedVersions *versions, const BibleStore *store, const QString &framesDir,
        QObject *parent = nullptr);

    int revision() const { return m_revision; }
    PassageQueueModel *queue() const { return m_queue; }
    VerseListModel *verses() const { return m_verses; }
    QVariantMap current() const;
    bool windowOpen() const { return m_windowOpen; }
    void setWindowOpen(bool open);

    const BibleReading &reading() const { return m_reading; }
    const ReadingView &view() const { return m_view; }
    bool hasInputs() const { return !m_bindings.isEmpty(); }
    // Ver ReadingBindings::targetOf.
    InputId targetOf(InputId input) const;

    // Os inputs do plugin mudaram (PluginHost): refaz os vínculos a partir do preset.
    void syncInputs();
    // Versões baixadas, removidas ou carregadas: redesenha tudo (sem mudar a leitura).
    void versionsChanged();
    // A resolução do projeto mudou (PluginHost::frameSize): redesenha tudo nela.
    void frameSizeChanged() { redrawAll(); }
    bool runAction(const QString &actionId, InputId input);

    // C++ (BibleCommands) e invocáveis. false: sem input Bíblia, passagem inválida, posição fora
    // da fila, a passagem atual (remover), versículo fora da passagem.
    // `verse` > 0: começa nesse versículo da passagem (o escolhido na janela); senão, no primeiro.
    bool presentPassage(const Passage &passage, int verse = 0);
    bool enqueuePassage(const Passage &passage);
    bool removeQueued(int index);
    bool moveQueued(int from, int to);
    bool jumpTo(InputId input, int verse);

    // {version, book, chapter, start, end, verse?} (BiblePicker::passage).
    Q_INVOKABLE bool present(const QVariantMap &passage);
    Q_INVOKABLE bool enqueue(const QVariantMap &passage) { return enqueuePassage(Passage::fromMap(passage)); }
    Q_INVOKABLE bool openQueued(int index);
    Q_INVOKABLE bool removeFromQueue(int index) { return removeQueued(index); }
    Q_INVOKABLE bool moveInQueue(int from, int to) { return moveQueued(from, to); }
    Q_INVOKABLE bool jump(int inputId, int verse) { return jumpTo(inputId, verse); }
    // Para a aba do input (ReadingMaps::inputView): estilo, passagem, tela atual e versículos;
    // vazio se não é um input Bíblia.
    Q_INVOKABLE QVariantMap inputView(int inputId) const;
    Q_INVOKABLE void setInputStyle(int inputId, const QVariantMap &style);
    // Por que present/enqueue recusariam `passage` (texto traduzido); vazio se aceitariam.
    Q_INVOKABLE QString refusal(const QVariantMap &passage) const;

signals:
    void changed();
    void windowOpenChanged();

private:
    bool step(InputId input, int delta);
    bool setVisible(const QString &actionId);
    bool acceptsPassage(const Passage &passage) const;
    void commit();
    void redrawAll();
    void publishState();
    void refreshVerses();

    plugin::PluginHost *m_host = nullptr;
    ReadingView m_view;
    ReadingOutput m_output; // panel.html (fonte web local) ou quadro PNG, e a linha do cartão
    BibleEvents m_events;
    ReadingBindings m_bindings;
    BibleReading m_reading;
    PassageQueueModel *m_queue = nullptr;
    VerseListModel *m_verses = nullptr;
    int m_revision = 0;
    bool m_windowOpen = false;
};

} // namespace fourclip::biblia
