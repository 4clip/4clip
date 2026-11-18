#pragma once

#include "FrameWriter.h"
#include "HymnEvents.h"
#include "HymnSource.h"
#include "InputBinding.h"
#include "PluginTypes.h"

#include <QHash>
#include <QObject>
#include <QVariantList>

namespace take::plugin {
class PluginHost;
}

namespace take::meuhinario {

// As apresentações do preset e os inputs Hinário que as mostram. Cada mudança (ação, hino
// novo, configuração trocada) redesenha os quadros de todos os inputs da apresentação e guarda
// o estado em cada um deles (preset). Telão e câmera na mesma apresentação andam juntos, cada
// um com as linhas por tela da sua configuração. Troca de hino ou de estrofe vira o evento
// hymn.changed (HymnEvents).
class PresentationHub : public QObject
{
    Q_OBJECT
    // Muda a cada alteração: o QML relê inputView/queue quando ela muda.
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    // Fila e hino da apresentação principal (janela Hinário).
    Q_PROPERTY(QVariantList queue READ queue NOTIFY changed)
    Q_PROPERTY(QVariantMap current READ current NOTIFY changed)
    Q_PROPERTY(bool windowOpen READ windowOpen WRITE setWindowOpen NOTIFY windowOpenChanged)

public:
    PresentationHub(plugin::PluginHost *host, HymnSource *source, LibraryStore *store, const QString &framesDir,
                    QObject *parent = nullptr);

    int revision() const { return m_revision; }
    QVariantList queue() const;
    QVariantMap current() const;
    bool windowOpen() const { return m_windowOpen; }
    void setWindowOpen(bool open);

    // Os inputs do plugin mudaram (PluginHost): refaz os vínculos a partir do preset.
    void syncInputs();
    // Configurações ou hinos do cache mudaram: redesenha tudo.
    void redrawAll();
    bool runAction(const QString &actionId, InputId input);

    // Para a aba do input: {settingId, presentation, hymn: {id, number, name}, visible, index,
    // count, slides: [{label, preview, verse, offset, chorus, current}]}
    Q_INVOKABLE QVariantMap inputView(int inputId) const;
    Q_INVOKABLE void setInputSetting(int inputId, int settingId);
    Q_INVOKABLE void jump(int inputId, int verse, int offset);
    // Janela Hinário (apresentação principal).
    Q_INVOKABLE void presentHymn(int hymnId);
    Q_INVOKABLE void enqueue(int hymnId);
    Q_INVOKABLE void moveInQueue(int from, int to);
    Q_INVOKABLE void removeFromQueue(int index);

signals:
    void changed();
    void windowOpenChanged();

private:
    InputId targetOf(InputId input) const;
    QString mainPresentation() const;
    PresentationSetting settingFor(int settingId) const;
    int linesFor(InputId input) const;
    bool step(InputId input, int delta);
    bool changeHymn(InputId input, int delta);
    void loadHymn(const QString &presentation, int hymnId, bool restart);
    void adoptPresentations(const QList<plugin::InputRef> &refs);
    void applyFirstHymns(const QList<plugin::InputRef> &refs);
    void commit(const QString &presentation);
    void redraw(InputId input);
    QString statusOf(InputId input) const;
    QVariantList slidesView(InputId input) const;

    plugin::PluginHost *m_host = nullptr;
    HymnSource *m_source = nullptr;
    LibraryStore *m_store = nullptr;
    FrameWriter m_frames;
    HymnEvents m_events;
    QList<InputId> m_order; // inputs do plugin na ordem da grade
    QHash<InputId, InputBinding> m_bindings;
    QHash<QString, Presentation> m_presentations;
    int m_revision = 0;
    bool m_windowOpen = false;
};

} // namespace take::meuhinario
